#include "Profiler.hpp"

extern "C" {
int64_t pf_jiffy_start,pf_jiffy_end;
int64_t *pf_array;
int64_t pf_cpu,pf_buf_in_ptr,pf_depth,pf_prof_active;

void ProfTimerIntHC(CTask *task);
uint8_t *TaskCallerCpp(CTask *task,int64_t depth,uint8_t saved_context,
                       const uintptr_t *frame);
void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
}

static bool pf_lock;
static uint64_t pf_generation;

// The timer and the commands share the sample buffer across CPUs.
class CProfilerLock
{
  uint64_t rflags;
public:
  CProfilerLock() : rflags(GetRFlags())
  {
    asm volatile("cli" ::: "memory");
    while (__atomic_test_and_set(&pf_lock,__ATOMIC_ACQUIRE))
      asm volatile("pause");
  }

  ~CProfilerLock()
  {
    __atomic_clear(&pf_lock,__ATOMIC_RELEASE);
    SetRFlags(rflags);
  }
};

extern "C" void ProfTimerIntCpp(CTask *task)
{
  if (!(__atomic_load_n(&pf_prof_active,__ATOMIC_ACQUIRE)&1) ||
      __atomic_test_and_set(&pf_lock,__ATOMIC_ACQUIRE))
    return;
  auto *cpu=CurrentCPU();
  if ((pf_prof_active&1) && cpu->num==pf_cpu) {
    const auto idle=reinterpret_cast<uintptr_t>(SYS_IDLE_PT);
    for (int64_t depth=0;depth<=pf_depth && pf_buf_in_ptr<PF_ARRAY_CNT;depth++) {
      const auto rip=task==cpu->idle_task ? idle :
          reinterpret_cast<uintptr_t>(TaskCallerCpp(task,depth,true,nullptr));
      pf_array[pf_buf_in_ptr++]=rip;
      pf_jiffy_end=__atomic_load_n(&cnts.jiffies,__ATOMIC_RELAXED);
    }
  }
  __atomic_clear(&pf_lock,__ATOMIC_RELEASE);
}

extern "C" void ProfCpp(int64_t depth,int64_t cpu_num)
{
  if (cpu_num<0 || cpu_num>=mp_cnt) {
    PutS("$LTRED$$BK,1$ERROR:$FG$$BK,0$ Invalid CPU\n");
    return;
  }
  int64_t *array=nullptr;
  {
    CProfilerLock lock;
    array=pf_array;
  }
  if (!array) {
    array=reinterpret_cast<int64_t *>(MAlloc(sizeof(int64_t)*PF_ARRAY_CNT,
                                             adam_task->data_heap));
    if (!array)
      return;
  }
  int64_t *unused=nullptr;
  {
    CProfilerLock lock;
    __atomic_store_n(&cpu_structs[pf_cpu].profiler_timer_irq,nullptr,__ATOMIC_RELEASE);
    if (pf_array && pf_array!=array)
      unused=array;
    else
      pf_array=array;
    pf_cpu=cpu_num;
    pf_depth=depth;
    pf_buf_in_ptr=0;
    pf_jiffy_end=pf_jiffy_start=__atomic_load_n(&cnts.jiffies,__ATOMIC_RELAXED);
    ++pf_generation;
    __atomic_fetch_or(&pf_prof_active,1,__ATOMIC_RELEASE);
    __atomic_store_n(&cpu_structs[pf_cpu].profiler_timer_irq,&ProfTimerIntHC,
                     __ATOMIC_RELEASE);
  }
  Free(unused);
}

extern "C" int64_t ProfCompareCpp(int64_t a,int64_t b)
{
  return int64_t(uint64_t(a)-uint64_t(b));
}

static void ProfRepLine(const char *fmt,int64_t hits,uint64_t elapsed,uint64_t value)
{
  const uint64_t args[]{F64DivBits(F64FromI64(100*hits),elapsed),uint64_t(hits),value};
  PrintCpp(fmt,3,args);
}

static void ProfCopy(int64_t *dst,const int64_t *src,size_t count)
{
  asm volatile("rep movsq" : "+D"(dst),"+S"(src),"+c"(count) : : "memory");
}

extern "C" void ProfRepCpp(int64_t filter_cnt,uint8_t leave_it)
{
  bool active;
  int64_t count,ticks;
  uint64_t generation;
  {
    CProfilerLock lock;
    active=__atomic_fetch_and(&pf_prof_active,~int64_t(1),__ATOMIC_ACQ_REL)&1;
    count=pf_buf_in_ptr;
    ticks=int64_t(uint64_t(pf_jiffy_end)-uint64_t(pf_jiffy_start));
    generation=++pf_generation;
  }
  if (!active)
    PutS("Profiler Not Active\n");
  if (count<=0 || count>PF_ARRAY_CNT) {
    PutS("No Profiler Statistic\n");
    return;
  }

  // Output callbacks can yield. A new Prof call can reuse the main buffer.
  auto *samples=reinterpret_cast<int64_t *>(MAlloc(sizeof(int64_t)*count,
                                                    CurrentTask()->data_heap));
  if (!samples) {
    PutS("No Profiler Statistic\n");
    return;
  }
  bool current;
  {
    CProfilerLock lock;
    current=generation==pf_generation;
    if (current)
      ProfCopy(samples,pf_array,count);
  }
  if (!current) {
    Free(samples);
    return;
  }
  QSortI64Native(samples,count,ProfCompareCpp);
  {
    CProfilerLock lock;
    if (generation==pf_generation)
      ProfCopy(pf_array,samples,count);
  }

  const auto elapsed=F64FromI64(ticks ? ticks : 1);
  constexpr auto total_fmt="$GREEN$%6.2f %08X:%s\n$FG$";
  char *last_name=nullptr;
  int64_t routine_total=0;
  for (int64_t i=0,hits;i<count;i+=hits) {
    const uint64_t rip=samples[i];
    hits=1;
    while (i+hits<count && uint64_t(samples[i+hits])==rip)
      ++hits;
    auto *name=StrPrintJoin(nullptr,"%p",1,&rip);
    if (name) {
      for (char *p=name;*p;p++)
        if (*p=='+') {
          *p=0;
          break;
        }
      if (!last_name || StrCmpCpp(reinterpret_cast<uint8_t *>(name),
                                  reinterpret_cast<uint8_t *>(last_name))) {
        if (last_name && *last_name && routine_total>=filter_cnt)
          ProfRepLine(total_fmt,routine_total,elapsed,reinterpret_cast<uintptr_t>(last_name));
        Free(last_name);
        last_name=name;
        routine_total=0;
      } else
        Free(name);
      routine_total+=hits;
    }
    if (hits>=filter_cnt)
      ProfRepLine("%6.2f %08X:%P\n",hits,elapsed,rip);
  }
  if (last_name && *last_name && routine_total>=filter_cnt)
    ProfRepLine(total_fmt,routine_total,elapsed,reinterpret_cast<uintptr_t>(last_name));
  Free(last_name);
  Free(samples);
  const auto seconds=F64DivBits(elapsed,F64FromI64(JIFFY_FREQ));
  PrintCpp("Total Time:%0.6fs\n",1,&seconds);

  CProfilerLock lock;
  if (generation==pf_generation) {
    __atomic_store_n(&cpu_structs[pf_cpu].profiler_timer_irq,
                     leave_it ? &ProfTimerIntHC : nullptr,__ATOMIC_RELEASE);
    if (leave_it)
      __atomic_fetch_or(&pf_prof_active,1,__ATOMIC_RELEASE);
  }
}
