#include "KernelB.hpp"
#include "../Compiler/CompilerA.hpp"

// Based on Terry A. Davis's public-domain Kernel/KDbg.HC.

extern "C" [[noreturn]] void SysHlt();
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

static uintptr_t BootDataLimit(uintptr_t addr)
{
  if (MEM_BOOT_BASE<=addr && addr<0xA0000)
    return 0xA0000;
  // Core zero and Adam retain their real records in the fixed boot area.
  constexpr auto fixed_limit=SYS_FIXED_AREA+sizeof(CSysFixedArea);
  if (SYS_FIXED_AREA<=addr && addr<fixed_limit)
    return fixed_limit;
  const auto bss_limit=reinterpret_cast<uintptr_t>(__bss_end);
  if (reinterpret_cast<uintptr_t>(__bss_start)<=addr && addr<bss_limit)
    return bss_limit;
  return 0;
}

bool ChkPtr(const void *ptr)
{
  const auto addr=reinterpret_cast<uintptr_t>(ptr);
  if (MEM_HEAP_BASE<=addr && addr<MEM_MAPPED_SPACE)
    return (*MemPageTable(addr)&1)!=0;
  return BootDataLimit(addr)!=0;
}

bool ChkPtrRange(const void *ptr, size_t size)
{
  auto addr = reinterpret_cast<uintptr_t>(ptr);
  if (!size)
    return ChkPtr(ptr);
  if (addr<MEM_HEAP_BASE || addr>=MEM_MAPPED_SPACE) {
    const auto limit=BootDataLimit(addr);
    return limit && size<=limit-addr;
  }
  if (size>UINTPTR_MAX-addr)
    return false;
  auto last = addr + size - 1;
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

[[noreturn]] static void BootFault(const CTask *task)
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


extern "C" char *SysGetStr2Cpp(int64_t)
{
  char buf[512];
  GetSCpp(buf, sizeof(buf), false);
  return StrNew(buf, CurrentTask()->data_heap);
}

constexpr uint8_t OC_BPT = 0xCC;
constexpr uint64_t RFLAG_TRAP = 1 << 8;

class CDbgLock
{
  uint64_t flags;

public:
  CDbgLock()
  {
    asm volatile("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
  }
  ~CDbgLock() { SetRFlags(flags); }
};

extern "C" CBpt *BptFindCpp(const uint8_t *addr, CTask *task, uint8_t rem)
{
  if (!task)
    task = CurrentTask();
  CDbgLock lock;
  CBpt *result = nullptr;
  auto **link = &task->bpt_lst;
  while (auto *item = *link) {
    if (item->addr == addr) {
      result = item;
      if (rem) {
        *link = item->next;
        continue;
      }
    }
    link = &item->next;
  }
  return result;
}

extern "C" uint64_t BptSCpp(uint8_t *addr, CTask *task, uint8_t live)
{
  if (!task)
    task = CurrentTask();
  CDbgLock lock;
  if (BptFindCpp(addr, task, false))
    return true;
  auto *item = reinterpret_cast<CBpt *>(CAlloc(sizeof(CBpt), task->data_heap));
  if (!item)
    return false;
  item->addr = addr;
  item->val = *addr;
  item->next = task->bpt_lst;
  task->bpt_lst = item;
  if (task == CurrentTask() && live)
    *addr = OC_BPT;
  return false;
}

extern "C" uint64_t BptRCpp(uint8_t *addr, CTask *task, uint8_t live,
                             uint8_t rem)
{
  if (!task)
    task = CurrentTask();
  CDbgLock lock;
  auto *item = BptFindCpp(addr, task, rem);
  if (!item)
    return false;
  if (task == CurrentTask() && live)
    *item->addr = item->val;
  if (rem)
    Free(item);
  return true;
}

extern "C" uint64_t BCpp(uint8_t *addr, CTask *task, uint8_t live)
{
  CDbgLock lock;
  if (BptFindCpp(addr, task, false)) {
    BptRCpp(addr, task, live, true);
    return true;
  }
  BptSCpp(addr, task, live);
  return false;
}

extern "C" int64_t B2Cpp(CTask *task, uint8_t live)
{
  if (!task)
    task = CurrentTask();
  CDbgLock lock;
  auto *item = task->bpt_lst;
  task->bpt_lst = nullptr;
  int64_t count = 0;
  while (item) {
    auto *next = item->next;
    if (task == CurrentTask() && live)
      *item->addr = item->val;
    Free(item);
    item = next;
    ++count;
  }
  return count;
}

extern "C" void GCpp(uintptr_t ip, CTask *task)
{
  if (!task)
    task = CurrentTask();
  if (ip != INVALID_PTR)
    task->rip = ip;
  if (BptFindCpp(reinterpret_cast<uint8_t *>(task->rip), task, false)) {
    PutS("\nDo one of the following, first:\n"
         ">S;\t\t\t//Single step\n"
         ">B2;\t\t\t//Clear all break points\n"
         ">G2;\t\t\t//Clear all break points and Go\n\n"
         "After resuming, <CTRL-ALT-n> next focus task\n"
         "After resuming, <CTRL-ALT-v> flushes scrn VGA cache\n");
    return;
  }
  __atomic_fetch_and(&task->task_flags, ~TASKF_DISABLE_BPTS, __ATOMIC_RELAXED);
  task->rflags &= ~RFLAG_TRAP;
  SuspendCpp(task, false);
  if (task != CurrentTask())
    ExitCpp();
  else if (IsDbgModeCpp() &&
           task->next_cc != reinterpret_cast<CCmpCtrl *>(&task->next_cc)) {
    PutS("Exit Dbg\n");
    task->last_cc->flags &= ~CCF_PMT;
  }
}

extern "C" void G2Cpp(uintptr_t ip, CTask *task)
{
  if (!task)
    task = CurrentTask();
  B2Cpp(task, true);
  if (auto target=ext[EXT_WIN_FOCUS])
    CallHolyC1(reinterpret_cast<uintptr_t>(target),reinterpret_cast<uintptr_t>(dbg.focus_task));
  VGAFlush();
  GCpp(ip, task);
}

extern "C" void SCpp(uintptr_t ip, CTask *task)
{
  if (!task)
    task = CurrentTask();
  CDbgLock lock;
  if (ip != INVALID_PTR)
    task->rip = ip;
  __atomic_fetch_or(&task->task_flags, TASKF_DISABLE_BPTS, __ATOMIC_RELAXED);
  task->rflags |= RFLAG_TRAP;
  SuspendCpp(task, false);
  if (task != CurrentTask())
    ExitCpp();
  else if (IsDbgModeCpp() &&
           task->next_cc != reinterpret_cast<CCmpCtrl *>(&task->next_cc))
    task->last_cc->flags &= ~CCF_PMT;
}

void DbgHelp()
{
  PutS("\nThe cmd line is basically the same as normal.\tHere are some common\n"
       "debugging commands.\n\n"
       ">EdLite(\"FileName\");\t\t//Edit file.\n"
       ">D(0x100000);\t\t\t//Dump page tables.\n"
       ">Dm(0x100000);\t\t\t//Dump page tables.\n"
       ">Dm(Fs,sizeof(CTask));\t\t//Dump current task record.\n"
       ">ClassRep(Fs,\"CTask\",1);\t//Dump current task record.\n"
       ">ClassRep(Fs,,1);\t\t//(It knows lastclass.)\n"
       ">CallerRep;\t\t\t//Stack trace report.\n"
       ">Da(_RSP);\t\t\t//Dump stk.\n"
       ">Dr;\t\t\t\t//Dump Regs.\n"
       ">1+2*3+&Print;\t\t\t//Show calculation res.\n"
       ">*(0x70000)(I64 *)=0x123456789;\t//Assign value to 0x70000-0x70007.\n"
       ">_RAX=0x1234;\t\t\t//Set RAX to 0x1234.\n"
       ">_RIP=&Break;\t\t\t//Set RIP.\n"
       ">I64 i;\t\t\t\t//Declare variable.\n"
       ">i=_RCX+_RDX;\t\t\t//Assign to variable.\n"
       ">U(&Print+0x8);\t\t\t//Unassemble Print.\n"
       ">Uf(\"Print\");\t\t\t//Unassembler function \"Print\".\n"
       ">Man(\"Print\");\t\t\t//Edit Src for \"Print\".\n"
       ">E(_RIP);\t\t\t//Edit Src Code.\n"
       ">Fix;\t\t\t\t//Edit Last Err Src Code.\n"
       ">B(&Main+0x20);\t\t\t//Toggle break point.\n"
       ">B2;\t\t\t\t//Clear all break points.\n"
       ">S;\t\t\t\t//Single step.\n"
       ">G;\t\t\t\t//Resume execution.\n"
       ">G2;\t\t\t\t//B2;VGAFlush;WinFocus;G;\n"
       ">Exit;\t\t\t\t//Exit (kill) task.\n\n"
       "After resuming, <CTRL-ALT-n> next focus task.\n"
       "After resuming, <CTRL-ALT-v> flushes scrn VGA cache.\n\n");
}

static void Dbg2(CTask *task)
{
  if (dbg.panic) {
    const auto *ui = reinterpret_cast<const CHashExport *>(
        HashFind("Ui", adam_task->hash_table, HTT_EXPORT_SYS_SYM));
    const auto *ip = reinterpret_cast<const uint8_t *>(task->rip);
    if (ui && ChkPtrRange(ip, 15)) {
      char buf[1024]{};
      CallHolyC5(ui->val, reinterpret_cast<uintptr_t>(buf),
                 reinterpret_cast<uintptr_t>(&ip), 64, 0, false);
      PutS(buf);
    }
  } else
    dbg.panic = true;
  const auto waiting = __atomic_fetch_and(&task->task_flags,
      ~TASKF_AWAITING_MSG, __ATOMIC_RELAXED) & TASKF_AWAITING_MSG;
  const auto win_inhibit = task->win_inhibit;
  task->win_inhibit = WIG_USER_TASK_DFT;
  sys_focus_task = task;
  kbd.scan_code = 0;
  const auto old_getstr2 = fp_getstr2;
  fp_getstr2 = reinterpret_cast<uintptr_t>(SysGetStr2HC);
  const bool old_single = SingleUserCpp(false);
  while (!ms_hard.install_attempts)
    _YIELD();
  SingleUserCpp(old_single);
  UserTaskCont();
  fp_getstr2 = old_getstr2;
  task->win_inhibit = win_inhibit;
  if (waiting)
    __atomic_fetch_or(&task->task_flags, TASKF_AWAITING_MSG, __ATOMIC_RELAXED);
  else
    __atomic_fetch_and(&task->task_flags, ~TASKF_AWAITING_MSG, __ATOMIC_RELAXED);
}

static void Fault3(CTask *task)
{
  PutS("\n\tTempleOS Debugger\n\n>Help;\t//For help.\n\n");
  BeepCpp(62, true);
  if (task->fault_num == I_DBG && dbg.msg) {
    const uint64_t msg = reinterpret_cast<uintptr_t>(dbg.msg);
    PrintCpp("\n!!! %s", 1, &msg);
    if (dbg.msg_num) {
      const uint64_t msg_num = dbg.msg_num;
      PrintCpp("%016X", 1, &msg_num);
    }
    PutS(" !!!\n\n");
  }
  if (dbg.panic)
    CallerRepCpp(task->rbp, task, nullptr);
  Dbg2(task);
}

extern "C" void Fault2(CTask *task)
{
  if (!(SYS_RUN_LEVEL & RLF_COMPILER) || CurrentCPU()->num)
    BootFault(task);
  const auto old_flags = text.raw_flags;
  const bool old_single = SingleUserCpp(true);
  if (!IsDbgModeCpp())
    dbg.focus_task = sys_focus_task;
  sys_focus_task = nullptr;
  if (task->fault_num == I_BPT)
    --task->rip;
  if (task->dbg_task) {
    if (auto target=ext[EXT_DBG_RESUME])
      CallHolyC2(reinterpret_cast<uintptr_t>(target),task->fault_num,
                 task->fault_err_code);
  } else {
    const bool old_raw = RawCpp(true);
    const bool old_silent = SilentCpp(false);
    text.raw_flags |= RWF_SHOW_DOLLAR | RWF_SCROLL;

    const uint64_t title = reinterpret_cast<uintptr_t>(task->task_title);
    PrintCpp("Task \"%s\"\n", 1, &title);
    const uint64_t fault = task->fault_num;
    const uint64_t args[]{fault, fault,
        reinterpret_cast<uintptr_t>("ST_INT_NAMES"), uint64_t(task->fault_err_code)};
    PrintCpp("Fault:0x%02X %Z\t\tErr Code:%08X\n", 4, args);
    const bool old_dbg = DbgModeCpp(true);
    const uint64_t context[]{uint64_t(task->rip), uint64_t(task->rip), uint64_t(task->rsp)};
    PrintCpp("RIP:%08X:%p  RSP:%08X\n", 3, context);
    if (task->fault_num == I_PAGE_FAULT) {
      uintptr_t addr;
      asm volatile("movq %%cr2,%0" : "=r"(addr));
      const uint64_t fault_addr[]{addr, addr};
      PrintCpp("Fault Addr:%08X:%p\n", 2, fault_addr);
    }
    Fault3(task);
    DbgModeCpp(old_dbg);
    SilentCpp(old_silent);
    RawCpp(old_raw);
    text.raw_flags = old_flags;
  }
  SingleUserCpp(old_single);
  if (__atomic_fetch_and(&task->task_flags, ~TASKF_KILL_AFTER_DBG,
                         __ATOMIC_RELAXED) &
      TASKF_KILL_AFTER_DBG)
    ExitCpp();
}

extern "C" void PanicCpp(const char *msg, int64_t msg_num, uint8_t panic)
{
  CDbgLock lock;
  dbg.msg = msg;
  dbg.msg_num = msg_num;
  dbg.panic = panic;
  asm volatile("int %0" : : "i"(I_DBG) : "cc", "memory");
}

extern "C" void DbgCpp(const char *msg, int64_t msg_num)
{
  PanicCpp(msg, msg_num, false);
}
