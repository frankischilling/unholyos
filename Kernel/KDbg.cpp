#include "KernelB.hpp"

extern "C" [[noreturn]] void SysHlt();
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

bool ChkPtr(const void *ptr)
{
  auto addr = reinterpret_cast<uintptr_t>(ptr);
  if (addr >= MEM_HEAP_BASE && addr < MEM_MAPPED_SPACE)
    return (*MemPageTable(addr) & 1) != 0;
  // Core zero and Adam retain their real records in the fixed boot area.
  if (addr >= SYS_FIXED_AREA && addr < SYS_FIXED_AREA + sizeof(CSysFixedArea))
    return true;
  return MEM_BOOT_BASE <= addr && addr < 0xA0000;
}

bool ChkPtrRange(const void *ptr, size_t size)
{
  auto addr = reinterpret_cast<uintptr_t>(ptr);
  if (!ChkPtr(ptr) || size > UINTPTR_MAX - addr)
    return false;
  if (!size)
    return true;
  auto last = addr + size - 1;
  if (addr < MEM_HEAP_BASE)
    return addr < 0xA0000 ? last < 0xA0000 :
           last < SYS_FIXED_AREA + sizeof(CSysFixedArea);
  if (last >= MEM_MAPPED_SPACE)
    return false;
  for (auto page = addr & ~(MEM_PAGE_SIZE - 1);;) {
    if (!(*MemPageTable(page) & 1))
      return false;
    if (last - page < MEM_PAGE_SIZE)
      return true;
    page += MEM_PAGE_SIZE;
  }
}

extern "C" uint64_t ChkPtrCpp(const void *ptr)
{
  return ChkPtr(ptr);
}

bool ChkCodePtr(uintptr_t addr)
{
  if (MEM_HEAP_BASE<=addr && addr<=MEM_HEAP_LIMIT) {
    const auto *page=MemPageTable(addr);
    return page && (*page&1);
  }
  return MEM_BOOT_BASE<=addr && addr<0xA0000;
}

extern "C" uint64_t ChkCodePtrCpp(uintptr_t addr)
{
  return ChkCodePtr(addr);
}

struct CStackBounds
{
  uintptr_t base,limit;

  bool Contains(uintptr_t addr,size_t size=0) const
  {
    return base && base<=addr && addr<=limit && size<=limit-addr;
  }
};

static CStackBounds TaskStack(const CTask &task)
{
  const auto *stk=task.stk;
  if (!ChkPtrRange(stk,sizeof(*stk)) || stk->stk_size<0)
    return {};
  const auto base=reinterpret_cast<uintptr_t>(stk+1);
  if (uint64_t(stk->stk_size)>UINTPTR_MAX-base)
    return {};
  return {base,base+stk->stk_size};
}

extern "C" uint64_t ChkOnStkCpp(uintptr_t ptr,const CTask *task)
{
  const auto flags=GetRFlags();
  asm volatile("cli" ::: "memory");
  const bool okay=task ? ChkPtrRange(task,sizeof(*task)) &&
                        TaskStack(*task).Contains(ptr)
                       : MEM_HEAP_BASE<=ptr && ptr<=MEM_HEAP_LIMIT;
  SetRFlags(flags);
  return okay;
}

extern "C" int64_t UnusedStkCpp(const CTask *task,uintptr_t rsp)
{
  const auto *current=CurrentTask();
  if (!task)
    task=current;
  const auto flags=GetRFlags();
  asm volatile("cli" ::: "memory");
  const auto stk=ChkPtrRange(task,sizeof(*task)) ? TaskStack(*task)
                                                 : CStackBounds{};
  const auto unused=stk.base
      ? int64_t((task==current ? rsp : uint64_t(task->rsp))-stk.base) : 0;
  SetRFlags(flags);
  return unused;
}

static uintptr_t StackWord(uintptr_t addr)
{
  uintptr_t value;
  MemCpy(&value,reinterpret_cast<const void *>(addr),sizeof(value));
  return value;
}

static uint8_t *Caller(uintptr_t frame,int64_t depth,CStackBounds stk)
{
  if (depth<0)
    return nullptr;
  while (stk.Contains(frame,2*sizeof(uintptr_t))) {
    if (!depth--)
      return reinterpret_cast<uint8_t *>(StackWord(frame+sizeof(uintptr_t)));
    const auto prev=StackWord(frame);
    if (prev<=frame)
      break;
    frame=prev;
  }
  return nullptr;
}

uint8_t *Caller(const uintptr_t *frame,int64_t depth,const CTask &task)
{
  return Caller(reinterpret_cast<uintptr_t>(frame),depth,TaskStack(task));
}

extern "C" uint8_t *CallerCpp(const uintptr_t *frame,int64_t depth)
{
  return Caller(frame,depth,*CurrentTask());
}

static bool StackTaskValid(CTask *task)
{
  return ChkPtrRange(task,sizeof(*task)) && TaskValidateCpp(task);
}

static uintptr_t TaskIP(const CTask &task,uintptr_t rsp,CStackBounds stk)
{
  if (uint64_t(task.rip)!=reinterpret_cast<uintptr_t>(_RET))
    return task.rip;
  return stk.Contains(rsp,sizeof(uintptr_t)) ? StackWord(rsp) : 0;
}

extern "C" uint8_t *TaskCallerCpp(CTask *task,int64_t num,uint8_t saved_context,
                                  const uintptr_t *frame)
{
  auto *current=CurrentTask();
  if (!task)
    task=current;
  if (num<0)
    return nullptr;
  if (task==current && !saved_context)
    return Caller(frame,num,*current);
  if (!StackTaskValid(task))
    return nullptr;
  const auto stk=TaskStack(*task);
  if (num)
    return Caller(task->rbp,num-1,stk);
  return reinterpret_cast<uint8_t *>(TaskIP(*task,task->rsp,stk));
}

extern "C" void StkRepCpp(CTask *task,const uintptr_t *frame)
{
  auto *current=CurrentTask();
  if (!task)
    task=current;
  if (!StackTaskValid(task))
    return;

  constexpr size_t STK_REP_LEN=32;
  uintptr_t words[STK_REP_LEN]{};
  const auto flags=GetRFlags();
  asm volatile("cli" ::: "memory");
  const auto stk=TaskStack(*task);
  auto rbp=uint64_t(task->rbp);
  auto rsp=uint64_t(task->rsp);
  if (task==current && stk.Contains(reinterpret_cast<uintptr_t>(frame),
                                    3*sizeof(uintptr_t))) {
    rbp=StackWord(reinterpret_cast<uintptr_t>(frame));
    rsp=reinterpret_cast<uintptr_t>(frame+3);
  }
  auto addr=TaskIP(*task,rsp,stk);
  if (stk.Contains(rsp)) {
    const size_t available=(stk.limit-rsp)/sizeof(uintptr_t);
    const size_t count=available<STK_REP_LEN ? available : STK_REP_LEN;
    MemCpy(words,reinterpret_cast<const void *>(rsp),count*sizeof(*words));
  }
  SetRFlags(flags);

  auto *old_hash=current->hash_table;
  current->hash_table=task->hash_table;
  for (size_t i=0;i<STK_REP_LEN;i++) {
    const uint64_t row[]{rsp+i*sizeof(uintptr_t),i*sizeof(uintptr_t),words[i]};
    PrintCpp("%08X [RSP+%04X]: %016X ",3,row);
    while (rsp<=rbp && stk.Contains(rbp,sizeof(uintptr_t)) &&
           !((rbp-rsp)%sizeof(uintptr_t))) {
      const size_t j=(rbp-rsp)/sizeof(uintptr_t);
      if (j>=i)
        break;
      addr=words[j+1];
      if (words[j]<=rbp)
        break;
      rbp=words[j];
    }
    if (words[i]==addr)
      PrintCpp("$RED$",0,nullptr);
    PrintCpp("%P$FG$\n",1,&row[2]);
  }
  PrintCpp("\n",0,nullptr);
  current->hash_table=old_hash;
}

extern "C" void CallerRepCpp(uintptr_t rbp,CTask *task,const uintptr_t *frame)
{
  auto *current=CurrentTask();
  if (!task)
    task=current;
  if (!StackTaskValid(task))
    return;
  if (!rbp)
    rbp=task==current ? reinterpret_cast<uintptr_t>(frame) : task->rbp;
  PrintCpp("CallerRep:\n",0,nullptr);
  const auto stk=TaskStack(*task);
  while (stk.Contains(rbp,2*sizeof(uintptr_t))) {
    const auto ptr=rbp+sizeof(uintptr_t);
    const auto addr=StackWord(ptr);
    const uint64_t row[]{ptr,addr,addr};
    PrintCpp("%08X:%08tX:%P\n",3,row);
    const auto prev=StackWord(rbp);
    if (prev<=rbp)
      break;
    rbp=prev;
  }
}

extern "C" void DCpp(const uint8_t *addr, int64_t cnt, uint8_t show_offset)
{
  auto *ptr = addr;
  while (cnt) {
    const uint64_t address = reinterpret_cast<uintptr_t>(ptr);
    const uint64_t pos = show_offset ? address-reinterpret_cast<uintptr_t>(addr)
                                     : address;
    PrintCpp(show_offset ? "%08X " : "%010X ", 1, &pos);
    const int64_t n = cnt > 16 ? 16 : cnt;
    int64_t i = 0;
    for (; i<n; i++) {
      const uint64_t byte = ptr[i];
      PrintCpp("%02X ", 1, &byte);
    }
    for (; i<16; i++)
      PutS("   ");
    for (i=0; i<n; i++) {
      auto ch = ptr[i];
      if (ch < CH_SHIFT_SPACE || ch == CH_BACKSPACE)
        ch = '.';
      PutCharsCpp(ch);
      if (ch == '$')
        PutCharsCpp(ch);
    }
    PutCharsCpp('\n');
    if (cnt <= 16)
      break;
    cnt -= 16;
    ptr += 16;
  }
}

extern "C" void DmCpp(const uint8_t *addr, int64_t cnt)
{
  DCpp(addr, cnt, false);
}

extern "C" void DaCpp(const uint8_t *const *addr, int64_t cnt)
{
  for (; cnt>0; cnt--, addr++) {
    const auto value = reinterpret_cast<uintptr_t>(*addr);
    const uint64_t args[]{reinterpret_cast<uintptr_t>(addr), value, value};
    PrintCpp("%08X:%08X,%P\n", 3, args);
  }
}

struct CRawDbgState
{
  uint64_t flags;
  bool raw, input_filter;
};

static CRawDbgState RawDbgEnter()
{
  const auto flags = GetRFlags();
  asm volatile("cli" ::: "memory");
  const bool raw = RawCpp(true);
  const bool input_filter =
      __atomic_fetch_and(&CurrentTask()->task_flags, ~TASKF_INPUT_FILTER_TASK,
                         __ATOMIC_RELAXED) &
      TASKF_INPUT_FILTER_TASK;
  return {flags, raw, input_filter};
}

static void RawDbgLeave(CRawDbgState state)
{
  SetRFlags(state.flags);
  auto *flags = &CurrentTask()->task_flags;
  if (state.input_filter)
    __atomic_fetch_or(flags, TASKF_INPUT_FILTER_TASK, __ATOMIC_RELAXED);
  else
    __atomic_fetch_and(flags, ~TASKF_INPUT_FILTER_TASK, __ATOMIC_RELAXED);
  RawCpp(state.raw);
}

extern "C" void RawPrintCpp(int64_t mS, const char *fmt, int64_t argc,
                            const uint64_t *argv)
{
  auto *buf = StrPrintJoin(nullptr, fmt, argc, argv);
  if (!buf)
    return;
  const auto state = RawDbgEnter();
  const uint64_t arg = reinterpret_cast<uintptr_t>(buf);
  PrintCpp("%s", 1, &arg);
  BusyCpp(int64_t(uint64_t(mS) << 10));
  RawDbgLeave(state);
  Free(buf);
}

extern "C" void RawDCpp(int64_t mS, const uint8_t *addr, int64_t cnt)
{
  const auto state = RawDbgEnter();
  DCpp(addr, cnt, true);
  BusyCpp(int64_t(uint64_t(mS) << 10));
  RawDbgLeave(state);
}

extern "C" void RawDmCpp(int64_t mS, const uint8_t *addr, int64_t cnt)
{
  const auto state = RawDbgEnter();
  DmCpp(addr, cnt);
  BusyCpp(int64_t(uint64_t(mS) << 10));
  RawDbgLeave(state);
}

extern "C" int64_t *TaskRegAddr(CTask *task, int64_t reg_num)
{
  switch (reg_num) {
  case 0:
    return &task->rax;
  case 1:
    return &task->rcx;
  case 2:
    return &task->rdx;
  case 3:
    return &task->rbx;
  case 4:
    return &task->rsp;
  case 5:
    return &task->rbp;
  case 6:
    return &task->rsi;
  case 7:
    return &task->rdi;
  case 8:
    return &task->r8;
  case 9:
    return &task->r9;
  case 10:
    return &task->r10;
  case 11:
    return &task->r11;
  case 12:
    return &task->r12;
  case 13:
    return &task->r13;
  case 14:
    return &task->r14;
  case 15:
    return &task->r15;
  }
  return nullptr;
}

constexpr int64_t RAWDR_COL = 40;

extern "C" void RawDrCpp(CTask *task)
{
  const auto old_col = text.raw_col;
  const bool old_raw = RawCpp(true);
  if (!task)
    task = CurrentTask();

  int64_t i = 0;
  for (; i < 16; i++) {
    text.raw_col = i * text.cols + RAWDR_COL;
    const uint64_t args[]{uint64_t(i),
                          reinterpret_cast<uintptr_t>("ST_U64_REGS"),
                          uint64_t(*TaskRegAddr(task, i))};
    PrintCpp("\xBA%3Z:%016X\n", 3, args);
  }

  text.raw_col = i++ * text.cols + RAWDR_COL;
  const uint64_t rip = task->rip;
  PrintCpp("\xBARIP:%016X\n", 1, &rip);

  const auto current_rip = uint64_t(CurrentTask()->rip);
  text.raw_col = i++ * text.cols + RAWDR_COL;
  const uint64_t location[]{uint64_t(text.cols - (RAWDR_COL + 1) - 1),
                            current_rip};
  PrintCpp("\xBA%-*tp\n", 2, location);

  text.raw_col = i++ * text.cols + RAWDR_COL;
  PutCharsCpp(0xBA);
  const auto *ip = reinterpret_cast<const uint8_t *>(current_rip);
  const auto *ui = (SYS_RUN_LEVEL & RLF_COMPILER) && ChkPtrRange(ip, 15)
                       ? reinterpret_cast<const CHashExport *>(HashFind(
                             "Ui", adam_task->hash_table, HTT_EXPORT_SYS_SYM))
                       : nullptr;
  if (ui) {
    char buf[1024]{};
    CallHolyC5(ui->val, reinterpret_cast<uintptr_t>(buf),
               reinterpret_cast<uintptr_t>(&ip), 64, 0, true);
    PutS(buf);
  } else
    PutCharsCpp('\n');

  text.raw_col = i * text.cols + RAWDR_COL;
  PutCharsCpp(0xC8);
  for (int64_t j = 0; j < text.cols - RAWDR_COL - 1; j++)
    PutCharsCpp(0xCD);

  text.raw_col = old_col;
  RawCpp(old_raw);
}

extern "C" void DrCpp(CTask *task)
{
  if (!task)
    task = CurrentTask();
  for (int64_t i = 0; i < 16; i++) {
    const uint64_t args[]{uint64_t(i),
                          reinterpret_cast<uintptr_t>("ST_U64_REGS"),
                          uint64_t(*TaskRegAddr(task, i))};
    PrintCpp("%3Z:%016X\n", 3, args);
  }
  const uint64_t rip = task->rip;
  PrintCpp("RIP:%016X\n",1,&rip);
}

extern "C" [[noreturn]] void BootFault(const CTask *task)
{
  SerialPutS("\r\nUnholyOS: fault ");
  SerialPutHex(task->fault_num);
  SerialPutS(", error ");
  SerialPutHex(task->fault_err_code);
  SerialPutS(", RIP ");
  SerialPutHex(task->rip);
  SerialPutS("\r\n");
  SysHlt();
}
