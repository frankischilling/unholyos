#include "KernelB.hpp"

constexpr uint32_t LAPIC_APIC_ID = 0xFEE00020, LAPIC_LDR = 0xFEE000D0,
                   LAPIC_DFR = 0xFEE000E0, LAPIC_SVR = 0xFEE000F0,
                   LAPIC_ICR_LOW = 0xFEE00300, LAPIC_ICR_HIGH = 0xFEE00310,
                   LAPIC_LVT_ERR = 0xFEE00370;
constexpr uint32_t LAPICF_APIC_ENABLED = 0x100;
constexpr size_t MEM_INTERRUPT_STK = MEM_DFT_STK;

extern "C" {
extern uint8_t COREAP_16BIT_INIT[], AP_GDT_PTR[], COREAP_16BIT_INIT_END[];
uint64_t mp_cnt_initial = 1, mp_cnt_lock = 1;
uint32_t mp_admission_closed, mp_start_ready;
CCPU *mp_sipi_cpus;
void CoreAPSethInitHC(), CoreAPSethTaskHC();
[[noreturn]] void _TASK_CONTEXT_RESTORE();
}

static volatile uint32_t &LAPIC(uint32_t reg)
{
  return *reinterpret_cast<volatile uint32_t *>(dev.uncached_alias + reg);
}

static bool MPIntReady()
{
  for (unsigned i = 0; i < 100000; ++i) {
    if (!(LAPIC(LAPIC_ICR_LOW) & 0x1000))
      return true;
    asm volatile("pause");
  }
  return false;
}

extern "C" void TSSBusy(int64_t tr,uint8_t val)
{
  auto *entry=reinterpret_cast<uint8_t *>(&SYS_GDT)+tr+4;
  if (val)
    asm volatile("lock btsl $9,(%0)" : : "r"(entry) : "cc","memory");
  else
    asm volatile("lock btrl $9,(%0)" : : "r"(entry) : "cc","memory");
}

extern "C" void MPInt(uint8_t num, int64_t cpu_num)
{
  if (cpu_num < 0 || cpu_num >= __atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE)) {
    if (SYS_RUN_LEVEL & RLF_MP)
      RaiseHolyC(0x65726F43746C754DULL); // MultCore
    return;
  }
  auto rflags = GetRFlags();
  asm volatile("cli" : : : "memory");
  while (LAPIC(LAPIC_ICR_LOW) & 0x1000)
    asm volatile("pause");
  LAPIC(LAPIC_ICR_HIGH) = uint32_t(dev.mp_apic_ids[cpu_num]) << 24;
  LAPIC(LAPIC_ICR_LOW) = 0x4000 | num;
  SetRFlags(rflags);
}

extern "C" void MPIntAll(uint8_t num)
{
  auto rflags = GetRFlags();
  asm volatile("cli" : : : "memory");
  while (LAPIC(LAPIC_ICR_LOW) & 0x1000)
    asm volatile("pause");
  LAPIC(LAPIC_ICR_LOW) = 0xC4800 | num;
  SetRFlags(rflags);
}

extern "C" void MPNMInt()
{
  LAPIC(LAPIC_ICR_LOW) = 0xC4400;
}

extern "C" void MPHalt()
{
  __atomic_store_n(&mp_cnt, 1, __ATOMIC_RELEASE);
  MPNMInt();
  BusyCpp(10000);
}

static void TSSDel(CTSS *tss)
{
  Free(tss->st2);
  Free(tss->st1);
  Free(tss->st0);
  Free(tss);
}

static CTSS *TSSNew(unsigned cpu_num, const CSysLimitBase &gdtr)
{
  auto *hc = adam_task->data_heap;
  auto *tss = reinterpret_cast<CTSS *>(CAlloc(sizeof(CTSS), hc));
  if (!tss)
    return nullptr;
  tss->io_map_offset = offsetof(CTSS, io_map);
  MemSet(tss->io_map, 0xFF, sizeof(tss->io_map));
  tss->st0 = MAlloc(MEM_INTERRUPT_STK, hc);
  tss->st1 = MAlloc(MEM_INTERRUPT_STK, hc);
  tss->st2 = MAlloc(MEM_INTERRUPT_STK, hc);
  if (!tss->st0 || !tss->st1 || !tss->st2) {
    TSSDel(tss);
    return nullptr;
  }
  tss->rsp0 = reinterpret_cast<uintptr_t>(tss->st0) + MSize(tss->st0);
  tss->rsp1 = reinterpret_cast<uintptr_t>(tss->st1) + MSize(tss->st1);
  tss->rsp2 = reinterpret_cast<uintptr_t>(tss->st2) + MSize(tss->st2);
  tss->tr = offsetof(CGDT,tr) + cpu_num * sizeof(CGDTEntry);
  tss->tr_ring3 = offsetof(CGDT,tr_ring3) + cpu_num * sizeof(CGDTEntry);
  auto address = reinterpret_cast<uintptr_t>(tss);
  auto write_descriptor = [&](uint16_t tr, uint64_t mask) {
    auto *entry = reinterpret_cast<uint64_t *>(gdtr.base + tr);
    entry[0] = mask | ((address & 0x00FFFFFF) << 16) |
               ((address & 0xFF000000) << 32);
    entry[1] = address >> 32;
  };
  write_descriptor(tss->tr, 0x008F89000000FFFF);
  write_descriptor(tss->tr_ring3, 0x008FE9000000FFFF);
  return tss;
}

static void MPAPICInit()
{
  auto *cpu = CurrentCPU();
  LAPIC(LAPIC_SVR) = LAPIC(LAPIC_SVR) | LAPICF_APIC_ENABLED;
  auto id = LAPIC(LAPIC_APIC_ID) >> 24;
  dev.mp_apic_ids[cpu->num] = id;
  LAPIC(LAPIC_LDR) = id << 24;
  LAPIC(LAPIC_DFR) = 0xF0000000;
  if (cpu->tss) {
    auto tr = cpu->tss->tr;
    asm volatile("ltr %0" : : "r"(tr) : "memory");
  }
  if (cpu->num)
    IntInit1();
}

extern "C" CCPU *CPUStructInitCpp(int64_t num, CCPU *cpu, CTask *seth_task)
{
  // SYS_INIT_PAGE_TABLES clears the fixed area before Core 0 starts.
  cpu->addr = cpu;
  cpu->num = num;
  // The pinned HolyC build rounded 0.01 to these bits.
  cpu->idle_factor = 0x1.47AE147AE147Cp-7;
  cpu->next_dying = cpu->last_dying =
      reinterpret_cast<CTaskDying *>(&cpu->next_dying);
  cpu->seth_task = seth_task;
  if (!num) {
    cpu_structs = cpu;
    mp_cnt = 1;
  }
  return cpu;
}

bool Core0TaskInit()
{
  auto *cpu = CurrentCPU();
  adam_task->gs = cpu;
  cpu->idle_task = SpawnCpp(0, nullptr, "Idle Task", -1, adam_task, 0, 0);
  if (!cpu->idle_task)
    return false;
  cpu->idle_task->task_flags |= TASKF_IDLE;
  return true;
}

extern "C" [[noreturn]] void CoreAPSethTaskCpp()
{
  auto *task = CurrentTask();
  for (;;) {
    asm volatile("sti" : : : "memory");
    do {
      TaskKillDying();
    } while (JobRunOne(GetRFlags(), task->srv_ctrl));
    asm volatile("cli" : : : "memory");
    // Check the queue again under the lock before marking Seth asleep.
    if (TaskJobIdle(task)) {
      _YIELD();
      __atomic_fetch_and(&task->task_flags, ~TASKF_IDLE, __ATOMIC_RELAXED);
    }
  }
}

extern "C" [[noreturn]] void CoreAPSethInitCpp()
{
  MPAPICInit();
  CurrentTask()->rip = reinterpret_cast<uintptr_t>(CoreAPSethTaskHC);
  _TASK_CONTEXT_RESTORE();
}

void Core0Init()
{
  mp_cnt_lock=0;
  CRAXRBCRCXRDX ee;
  CPUId(1,&ee);
  if (!(ee.rdx & (1 << 9)))
    return;
  uint32_t eax,edx;
  asm volatile("rdmsr" : "=a"(eax), "=d"(edx) : "c"(0x1B));
  if (edx || (eax & ~0x100U) != 0xFEE00800)
    return;

  CSysLimitBase gdtr;
  asm volatile("sgdt %0" : "=m"(gdtr));
  CurrentCPU()->tss = TSSNew(0, gdtr);
  MPAPICInit();
}

extern "C" void Core0StartMP()
{
  auto *bsp = CurrentCPU();
  if (!bsp->tss)
    return;
  auto *slots = reinterpret_cast<CCPU *>(
      CAlloc(sizeof(CCPU) * MP_PROCESSORS_NUM, adam_task->code_heap));
  if (!slots)
    return;
  CSysLimitBase gdtr;
  asm volatile("sgdt %0" : "=m"(gdtr));
  auto *start = reinterpret_cast<uint8_t *>(MP_VECT_ADDR);
  MemCpy(start, COREAP_16BIT_INIT, COREAP_16BIT_INIT_END - COREAP_16BIT_INIT);
  MemCpy(start + (AP_GDT_PTR - COREAP_16BIT_INIT), &gdtr, sizeof(gdtr));
  mp_sipi_cpus = slots;
  __atomic_store_n(&mp_cnt_initial, 1, __ATOMIC_RELEASE);
  __atomic_store_n(&mp_admission_closed, 0, __ATOMIC_RELEASE);
  __atomic_store_n(&mp_cnt_lock, 0, __ATOMIC_RELEASE);

  LAPIC(LAPIC_LVT_ERR) = (LAPIC(LAPIC_LVT_ERR) & ~0xFFU) | (MP_VECT_ADDR >> 12);
  asm volatile("wbinvd" : : : "memory");
  if (MPIntReady()) {
    LAPIC(LAPIC_ICR_LOW) = 0xC4500;
    BusyCpp(10000);
    if (MPIntReady())
      LAPIC(LAPIC_ICR_LOW) = 0xC4600 | (MP_VECT_ADDR >> 12);
    BusyCpp(200);
    if (MPIntReady())
      LAPIC(LAPIC_ICR_LOW) = 0xC4600 | (MP_VECT_ADDR >> 12);
    BusyCpp(100000);
  }
  while (__atomic_fetch_or(&mp_cnt_lock, uint64_t{1}, __ATOMIC_ACQUIRE) & 1)
    asm volatile("pause");
  __atomic_store_n(&mp_admission_closed, 1, __ATOMIC_RELEASE);
  const auto count = __atomic_load_n(&mp_cnt_initial, __ATOMIC_RELAXED);
  const auto found = count < MP_PROCESSORS_NUM ? count : MP_PROCESSORS_NUM;
  if (found == 1) {
    Free(slots);
    return;
  }

  unsigned ready = 1;
  for (; ready < found; ++ready) {
    auto *cpu = CPUStructInitCpp(ready, &slots[ready], nullptr);
    auto *seth = SpawnCpp(reinterpret_cast<uintptr_t>(CoreAPSethInitHC),
                           nullptr, "Seth Task CPU00", -1, adam_task, MEM_DFT_STK, 0);
    auto *idle = SpawnCpp(0, nullptr, "Idle Task", -1, adam_task, 0, 0);
    cpu->tss = seth && idle ? TSSNew(ready, gdtr) : nullptr;
    if (!cpu->tss) {
      TaskDel(idle);
      TaskDel(seth);
      break;
    }
    constexpr char hex[] = "0123456789ABCDEF";
    seth->task_name[13] = seth->task_title[13] = hex[ready >> 4];
    seth->task_name[14] = seth->task_title[14] = hex[ready & 15];
    seth->rflags = 0;
    seth->gs = cpu;
    idle->task_flags |= TASKF_IDLE;
    cpu->idle_task = idle;
    cpu->seth_task = seth;
  }
  if (ready > 1) {
    auto flags = GetRFlags();
    asm volatile("cli" : : : "memory");
    slots[0] = *bsp;
    slots[0].next_dying = slots[0].last_dying =
        reinterpret_cast<CTaskDying *>(&slots[0].next_dying);
    slots[0].addr = &slots[0];
    slots[0].idle_task->gs = adam_task->gs = &slots[0];
    // The bootstrap core creates the other idle records with Adam as parent.
    for (unsigned i = 1; i < ready; ++i)
      slots[i].idle_task->gs = &slots[0];
    cpu_structs = slots;
    auto address = reinterpret_cast<uintptr_t>(slots);
    asm volatile("wrmsr" : : "c"(0xC0000101), "a"(uint32_t(address)),
                 "d"(uint32_t(address >> 32)) : "memory");
    SetRFlags(flags);
  }
  __atomic_store_n(&mp_start_ready, ready, __ATOMIC_RELEASE);
  unsigned started = 1;
  for (; started < ready; ++started) {
    auto &flags = slots[started].seth_task->task_flags;
    for (unsigned wait = 0; wait < 1000; ++wait) {
      if (__atomic_load_n(&flags, __ATOMIC_ACQUIRE) & TASKF_AWAITING_MSG)
        break;
      BusyCpp(100);
    }
    if (!(__atomic_load_n(&flags, __ATOMIC_ACQUIRE) & TASKF_AWAITING_MSG))
      break;
  }
  __atomic_store_n(&mp_cnt, started, __ATOMIC_RELEASE);
}

extern "C" CJob *JobQueCpp(uintptr_t addr, uint8_t *data, int64_t target_cpu,
                           int64_t flags, int64_t job_code, const char *aux_str,
                           int64_t aux1, int64_t aux2)
{
  if (target_cpu < 0 || target_cpu >= __atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE))
    RaiseHolyC(0x65726F43746C754DULL); // MultCore
  auto *hc = adam_task->data_heap;
  auto *job = reinterpret_cast<CJob *>(CAlloc(sizeof(CJob), hc));
  if (!job)
    return nullptr;
  if (aux_str)
    job->aux_str = reinterpret_cast<uint8_t *>(StrNew(aux_str, hc));
  job->job_code = job_code;
  job->addr = reinterpret_cast<decltype(job->addr)>(addr);
  job->fun_arg = data;
  job->flags = flags;
  job->aux1 = aux1;
  job->aux2 = aux2;
  if ((aux_str && !job->aux_str) ||
      !JobPost(job, cpu_structs[target_cpu].seth_task)) {
    JobDelCpp(job);
    return nullptr;
  }
  return job;
}
