#include "../Adam/Ctrls/CtrlsA.hpp"
#include "../Adam/Menu.hpp"
#include "KExts.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void UserCmdLineHC();

extern "C" void AdamLogCpp(const char *fmt,int64_t argc,const uint64_t *argv);

extern "C" void ExitLogCpp(const uintptr_t *frame)
{
  const auto &task=*CurrentTask();
  uint64_t callers[6];
  callers[0]=reinterpret_cast<uintptr_t>(__builtin_return_address(0));
  for (size_t i=1;i<6;i++)
    callers[i]=reinterpret_cast<uintptr_t>(Caller(frame,i-1,task));
  AdamLogCpp("%p:%p:%p:%p:%p:%p\n",6,callers);
}

extern "C" void ExitCpp()
{
  auto *task = CurrentTask();
  if (task == sys_focus_task && IsDbgModeCpp()) {
    __atomic_fetch_or(&task->task_flags, TASKF_KILL_AFTER_DBG, __ATOMIC_RELAXED);
    GCpp(INVALID_PTR, task);
  } else
    Exit();
}

bool CmpCall(CCmpState &state,const uint8_t *machine,uint64_t &result)
{
  if (CallHolyC0Checked(machine, &result))
    return true;
  state.jit_exception = CurrentTask()->except_ch;
  return false;
}

static void ExeCmdLineTitle(CTask &task, const CLexFile *file);

class CExeCmdLineTitle
{
public:
  explicit CExeCmdLineTitle(CTask &task) : task(task), title_src(task.title_src)
  {
    MemCpy(title,task.task_title,sizeof(title));
    if (title_src!=TTS_LOCKED_CONST)
      task.title_src=TTS_CUR_LEX;
  }

  ~CExeCmdLineTitle()
  {
    if (task.title_src!=TTS_LOCKED_CONST) {
      task.title_src=title_src;
      MemCpy(task.task_title,title,sizeof(title));
    }
  }

  void Update(const CLexFile *file)
  {
    if (task.title_src==TTS_CUR_LEX)
      ExeCmdLineTitle(task,file);
  }

private:
  static constexpr uint8_t TTS_LOCKED_CONST=1,TTS_CUR_LEX=4;
  CTask &task;
  uint8_t title_src,title[sizeof(CTask::task_title)];
};

[[gnu::noinline]] static void ExeCmdLineAnswer(CTask &task,CCmpCtrl &cc,
                                                uint64_t result,uint8_t type,
                                                uint64_t start)
{
  task.answer=static_cast<int64_t>(result);
  task.answer_type=type;
  if (start && cnts.time_stamp_freq>0) {
    auto elapsed=F64DivBits(F64FromI64(GetTSC()-start),
                            F64FromI64(cnts.time_stamp_freq));
    MemCpy(&task.answer_time,&elapsed,sizeof(elapsed));
  }
  task.new_answer=true;
  cc.pmt_line=0;
}

bool ExeCmdLine(CCmpState &state, uint64_t &result)
{
  auto &cc=state.cc;
  CExeCmdLineTitle title(*CurrentTask());
  result = 0;
  while (cc.token != TK_EOF &&
         (cc.token != '}' || !(cc.flags & CCF_EXE_BLK))) {
    title.Update(cc.lex_include_stk);
    uint8_t *machine;
    CRawType type;
    if (!LexStmt2Bin(state, machine, type))
      return false;
    if (state.jit_exception) {
      Free(machine);
      return false;
    }
    if (machine) {
      const bool keep = cc.flags & CCF_HAS_MISC_DATA;
      if (keep && state.retained_code &&
          !ExeCodeRetain(state.retained_code, machine, CurrentTask()->data_heap)) {
        Free(machine);
        return false;
      }
      bool okay = true;
      if (!(cc.flags & CCF_JUST_LOAD)) {
        const auto start = cc.flags & CCF_CMD_LINE ? GetTSC() : 0;
        okay = CmpCall(state, machine, result);
        if (okay)
          ExeCmdLineAnswer(*CurrentTask(),cc,result,type,start);
      }
      if (!keep)
        Free(machine);
      if (!okay)
        return false;
    }
  }
  if (cc.flags & CCF_JUST_LOAD)
    result = 1;
  return !state.jit_exception;
}

static void ExeCmdLineTitle(CTask &task, const CLexFile *file)
{
  if (!file)
    return;
  auto *dst = task.task_title;
  const auto *limit = dst + sizeof(task.task_title) - 1;
  if (file->flags & LFSF_DOC) {
    auto *entry = file->cur_entry;
    while (entry && file->doc && entry != &file->doc->head && dst < limit) {
      if (entry->Type() == DOCT_TEXT && entry->tag) {
        auto *src = entry->tag;
        while (*src && dst < limit)
          *dst++ = *src++;
      } else if (entry->Type() == DOCT_TAB || entry->Type() == DOCT_NEW_LINE)
        *dst++ = '.';
      entry = entry->next;
    }
  } else {
    auto *src = file->line_start;
    if (!src || !*src)
      return;
    while (*src && dst < limit)
      *dst++ = *src++;
  }
  *dst = 0;
}

extern "C" uint64_t ExeCmdLineCpp(CCmpCtrl *cc)
{
  if (!cc)
    RaiseHolyC(COMPILER_ERROR);
  if (__atomic_load_n(&compiler_imports, __ATOMIC_ACQUIRE)) {
    uint64_t result;
    int64_t exception;
    if (ExeCmdLineRun(*cc,result,&exception,false))
      return cc->flags&CCF_JUST_LOAD ? !cc->error_cnt : result;
    if (exception)
      RethrowHolyC();
    RaiseHolyC(COMPILER_ERROR);
  }
  auto &task = *CurrentTask();
  const auto *lex = reinterpret_cast<const CHashExport *>(
      HashFind("LexStmt2Bin", task.hash_table, HTT_EXPORT_SYS_SYM));
  if (!lex || !lex->val ||
      (lex->sym.hash.type & (HTF_IMPORT | HTF_UNRESOLVED)))
    RaiseHolyC(COMPILER_ERROR);
  const auto lex_stmt = lex->val;
  CExeCmdLineTitle title(task);
  uint64_t result = 0;
  while (cc->token != TK_EOF &&
         (cc->token != '}' || !(cc->flags & CCF_EXE_BLK))) {
    title.Update(cc->lex_include_stk);
    cc->flags &= ~CCF_HAS_MISC_DATA;
    int64_t type = RT_I64;
    auto address = CallHolyC3(lex_stmt, reinterpret_cast<uintptr_t>(cc),
                             reinterpret_cast<uintptr_t>(&type), CMPF_PRS_SEMICOLON);
    if (uint64_t(address) == INVALID_PTR)
      continue;
    auto *machine = reinterpret_cast<uint8_t *>(address);
    if (!(cc->flags & CCF_JUST_LOAD)) {
      auto start = GetTSC();
      result = CallHolyC0(machine);
      ExeCmdLineAnswer(task,*cc,result,type,start);
    }
    if (!(cc->flags & CCF_HAS_MISC_DATA))
      Free(machine);
  }
  return cc->flags & CCF_JUST_LOAD ? !cc->error_cnt : result;
}

void UserTaskCont()
{
  auto *task = CurrentTask();
  for (;;) {
    const auto result=ExePutS(nullptr,nullptr,CCF_CMD_LINE|CCF_PMT|CCF_QUESTION_HELP);
    if (result.okay)
      break;
    auto *doc = task->put_doc;
    if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
      break;
    if (auto unlock = doc_imports.DocUnlock)
      CallHolyC1(unlock, reinterpret_cast<uintptr_t>(doc));
    if (auto bottom = doc_imports.DocBottom)
      CallHolyC1(bottom, reinterpret_cast<uintptr_t>(doc));
    if (result.exception || result.parse_error) {
      uint64_t tag = result.exception ? result.exception : COMPILER_ERROR;
      PrintCpp("Except:%c\n", 1, &tag);
    } else
      PutS("Syntax Error\n");
    task->new_answer = false;
  }
}

extern "C" void UserCmdLineCpp(int64_t)
{
  auto *task = CurrentTask();
  task->win_inhibit = WIG_USER_TASK_DFT;
  CallExtStr0("UserStartUp");
  if (!(__atomic_fetch_or(&task->display_flags, DISPLAYF_SHOW, __ATOMIC_RELAXED) &
        DISPLAYF_SHOW))
    PanicCpp(nullptr, 0, false);
  if (task->put_doc && task->put_doc->doc_signature == DOC_SIGNATURE_VAL)
    UserTaskCont();
}

extern "C" CTask *UserCpp(const char *fmt, int64_t argc, const uint64_t *argv)
{
  auto *task = SpawnCpp(reinterpret_cast<uintptr_t>(UserCmdLineHC), nullptr,
                        nullptr, -1, nullptr, 0, JOBF_ADD_TO_QUE);
  if (!task)
    return nullptr;
  TaskWaitCpp(task, false);
  if (fmt) {
    if (auto *text = StrPrintJoin(nullptr, fmt, argc, argv)) {
      XTalk(task, text, 0, nullptr);
      Free(text);
    }
  }
  return task;
}

extern "C" [[noreturn]] void SrvTaskContCpp()
{
  auto *task = CurrentTask();
  auto flags = GetRFlags();
  FlushMsgsCpp(task);
  for (;;) {
    asm volatile("cli" : : : "memory");
    if (JobsHndlrCpp(flags, task) && task->title_src == TTS_TASK_NAME)
      MemCpy(task->task_title, task->task_name, sizeof(task->task_name));
    FlushMsgsCpp(task);
    if (TaskJobIdle(task))
      _YIELD();
    SetRFlags(flags);
  }
}

extern "C" [[noreturn]] void SrvCmdLineCpp(int64_t)
{
  CurrentTask()->win_inhibit = WIG_USER_TASK_DFT;
  CallExtStr0("SrvStartUp");
  SrvTaskContCpp();
}

static int64_t sys_num_spawned_tasks;
uint64_t task_tree_flags;

struct CTaskEnding
{
  CTaskEnding *next, *last;
  CTask *task;
};

static CTaskEnding task_ending{&task_ending, &task_ending, nullptr};

// Called with task_tree_flags locked.
bool TaskCanParent(CTask *task)
{
  if (!TaskValidateCpp(task))
    return false;
  for (auto *entry = task_ending.next; entry != &task_ending;
       entry = entry->next)
    if (entry->task == task)
      return false;
  return true;
}

static CFPU *TaskFPUInit(CHeapCtrl *hc, const CFPU *initial)
{
  auto *fpu = reinterpret_cast<CFPU *>(MAllocAligned(sizeof(CFPU), 16, hc));
  if (!fpu)
    return nullptr;
  MemCpy(fpu, initial, sizeof(CFPU));
  return fpu;
}

static CTaskStk *TaskStkNew(size_t size, CTask *task)
{
  if (size > SIZE_MAX - sizeof(CTaskStk))
    return nullptr;
  // Keep active stack writes off the following code page after bootstrap.
  const bool align_end =
      (SYS_RUN_LEVEL & RLF_FULL_HEAPS) && task->code_heap == task->data_heap;
  auto *ptr = align_end
                  ? MAllocStack(size + sizeof(CTaskStk), task->data_heap)
                  : MAlloc(size + sizeof(CTaskStk), task->data_heap);
  if (!ptr)
    return nullptr;
  auto *stk = reinterpret_cast<CTaskStk *>(ptr);
  stk->next_stk = nullptr;
  stk->stk_ptr = 0;
  stk->stk_size = MSize(ptr) - sizeof(CTaskStk);
  return stk;
}

extern "C" CTaskStk *TaskStkGrowAlloc(size_t size,size_t argc)
{
  auto *stk=TaskStkNew(size,CurrentTask());
  if (stk && argc<uint64_t(stk->stk_size)/sizeof(uint64_t))
    return stk;
  Free(stk);
  RaiseHolyC(0x6D654D74754FULL); // OutMem
}

extern "C" CTask *TaskInitCpp(CTask *task, size_t stk_size)
{
  auto *area = reinterpret_cast<CSysFixedArea *>(SYS_FIXED_AREA);
  auto *hc = task->code_heap;
  QueInit(hc->next_mem_blk, hc->last_mem_blk);
  hc->last_mergable = nullptr;
  if (task->data_heap != hc) {
    QueInit(task->data_heap->next_mem_blk, task->data_heap->last_mem_blk);
    task->data_heap->last_mergable = nullptr;
  }

  task->addr = task->next_task = task->last_task =
      task->next_input_filter_task = task->last_input_filter_task = task;
  task->task_num = __atomic_fetch_add(&sys_num_spawned_tasks, 1, __ATOMIC_RELAXED);
  task->rflags = 0x200;
  task->win_inhibit = WIG_TASK_DFT;
  task->next_child_task = task->last_child_task = reinterpret_cast<CTask *>(
      reinterpret_cast<uintptr_t>(&task->next_child_task) -
      offsetof(CTask, next_sibling_task));

  JobCtrlInit(&task->srv_ctrl);
  QueInit(task->next_cc, task->last_cc);
  QueInit(task->next_except, task->last_except);
  QueInit(task->next_ctrl, task->last_ctrl);
  QueInit(task->next_ode, task->last_ode);

  auto *data = task->data_heap;
  if (!(task->fpu_mmx = TaskFPUInit(data, &area->init_fpu_mmx)))
    return nullptr;
  if (!(task->hash_table = HashTableNew(1024, data)))
    return nullptr;
  if (!(task->stk = TaskStkNew(stk_size ? stk_size : MEM_DFT_STK, task)))
    return nullptr;
  task->rsp = reinterpret_cast<uintptr_t>(task->stk + 1) + task->stk->stk_size;

  task->text_attr = 0xF1;
  task->border_attr = DrvTextAttrGetCpp(':');
  task->border_src = task->title_src = 0;
  task->win_left = 1;
  task->win_right = text.cols - 2;
  task->win_top = 13;
  task->win_bottom = text.rows - 2;

  const char *home = blkdev.home_dir;
  if (home)
    task->cur_dv = PathDrive(*task, *home);
  task->cur_dir = StrNew(home ? home + 2 : HOME_DIR, data);
  if (!task->cur_dir)
    return nullptr;

  uint32_t lo, hi;
  asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
  task->rand_seed ^= (uint64_t{hi} << 32) | lo;
  return task;
}

extern "C" uint64_t TaskValidateCpp(CTask *task)
{
  auto addr = reinterpret_cast<uintptr_t>(task);
  return addr && addr <= INT32_MAX && task->addr == task &&
         __atomic_load_n(&task->task_signature, __ATOMIC_ACQUIRE) == TASK_SIGNATURE_VAL;
}

extern "C" int64_t BirthWaitCpp(CTask **_task,int64_t task_num)
{
  for (;;) {
    auto *task=__atomic_load_n(_task,__ATOMIC_ACQUIRE);
    if (TaskValidateCpp(task) && task->task_num!=task_num)
      return task->task_num;
    _YIELD();
  }
}

extern "C" void DeathWaitCpp(CTask **_task,uint8_t send_exit)
{
  if (send_exit) {
    auto *task=__atomic_load_n(_task,__ATOMIC_ACQUIRE);
    if (TaskValidateCpp(task)) {
      TaskWaitCpp(task,true);
      XTalk(__atomic_load_n(_task,__ATOMIC_ACQUIRE),"Exit;\n",0,nullptr);
    }
  }
  while (TaskValidateCpp(__atomic_load_n(_task,__ATOMIC_ACQUIRE)))
    _YIELD();
}

void TaskLock(CTask *task)
{
  while (
      __atomic_fetch_or(&task->task_flags, TASKF_TASK_LOCK, __ATOMIC_ACQUIRE) &
      TASKF_TASK_LOCK)
    asm volatile("pause");
}

void TaskUnlock(CTask *task)
{
  __atomic_fetch_and(&task->task_flags, ~TASKF_TASK_LOCK, __ATOMIC_RELEASE);
}

extern "C" void TaskDerivedValsUpdateCpp(CTask *task, uint8_t update_z_buf)
{
  if (!task)
    task = CurrentTask();
  auto flags = GetRFlags();
  asm volatile("cli" ::: "memory");
  TaskLock(task);
  WinDerivedValsUpdate(task);
  const auto update=fp_update_ctrls;
  if (update==reinterpret_cast<uintptr_t>(CtrlsUpdateHC))
    CtrlsUpdate(task);
  else if (update)
    CallHolyC1(update,reinterpret_cast<uintptr_t>(task));
  if (update_z_buf && (task->display_flags & DISPLAYF_SHOW))
    __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1, __ATOMIC_RELAXED);
  TaskUnlock(task);
  SetRFlags(flags);
}

bool KillTask(CTask *task, bool wait)
{
  if (!TaskValidateCpp(task) || task == sys_winmgr_task ||
      task == task->gs->seth_task)
    return false;
  __atomic_fetch_or(&task->task_flags, TASKF_KILL_TASK, __ATOMIC_RELAXED);
  if (wait) {
    do {
      _YIELD();
    } while (TaskValidateCpp(task) &&
             (__atomic_load_n(&task->task_flags, __ATOMIC_RELAXED) &
              TASKF_KILL_TASK));
  }
  return true;
}

extern "C" uint64_t KillCpp(CTask *task, uint8_t wait, uint8_t just_break)
{
  if (!TaskValidateCpp(task))
    return false;
  if (!just_break)
    return KillTask(task, wait);
  // The reference Break branch acts on the caller when the supplied task
  // differs from Fs. For Fs it schedules the Ctrl-Alt-C path instead.
  if (task != CurrentTask()) {
    BreakCpp();
    return false;
  }
  sys_focus_task = task;
  __atomic_fetch_or(&sys_ctrl_alt_flags, 1U << CTRL_ALT_C, __ATOMIC_RELAXED);
  return true;
}

extern "C" uint64_t SuspendCpp(CTask *task, uint8_t state)
{
  if (!task)
    task = CurrentTask();
  const auto flags = GetRFlags();
  asm volatile("cli" ::: "memory");
  uint32_t old = 0;
  if (TaskValidateCpp(task))
    old = state
        ? __atomic_fetch_or(&task->task_flags, TASKF_SUSPENDED, __ATOMIC_RELAXED)
        : __atomic_fetch_and(&task->task_flags, ~TASKF_SUSPENDED, __ATOMIC_RELAXED);
  SetRFlags(flags);
  return (old & TASKF_SUSPENDED) != 0;
}

extern "C" uint64_t IsSuspendedCpp(CTask *task)
{
  if (!task)
    task = CurrentTask();
  return TaskValidateCpp(task) &&
         (__atomic_load_n(&task->task_flags, __ATOMIC_RELAXED) & TASKF_SUSPENDED);
}

void TaskDel(CTask *task)
{
  if (!task)
    return;
  WinDocReleaseForget(nullptr,task);
  MenuForgetTask(task);
  auto *code = task->code_heap;
  auto *data = task->data_heap;
  HeapCtrlDel(code);
  if (data != code)
    HeapCtrlDel(data);
  Free(task);
}

extern "C" CTask *SpawnQueCpp(uintptr_t fp_start_addr,uint8_t *data,
                              const char *name,int64_t target_cpu,CTask *parent,
                              int64_t stk_size,uint64_t flags)
{
  auto *job = JobQueCpp(fp_start_addr, data, target_cpu,
                        flags & ~JOBF_FREE_ON_COMPLETE, JOBT_SPAWN_TASK, name,
                        reinterpret_cast<intptr_t>(parent), stk_size);
  if (!job)
    return nullptr;
  auto *caller = CurrentTask();
  while (!(__atomic_load_n(&job->flags, __ATOMIC_ACQUIRE) & JOBF_DONE)) {
    __atomic_fetch_or(&caller->task_flags, TASKF_IDLE, __ATOMIC_RELAXED);
    _YIELD();
  }
  __atomic_fetch_and(&caller->task_flags, ~TASKF_IDLE, __ATOMIC_RELAXED);
  auto *task = job->spawned_task;
  JobResGetCpp(job);
  return task;
}

extern "C" CTask *SpawnCpp(uintptr_t fp_start_addr, uint8_t *data,
                          const char *task_name, int64_t target_cpu,
                          CTask *parent, int64_t stk_size, uint64_t flags)
{
  if (stk_size < 0 ||
      (!fp_start_addr && (flags & JOBF_ADD_TO_QUE)))
    return nullptr;
  auto *cpu = CurrentCPU();
  // Adam can create local workers before its Seth queue starts serving jobs.
  if (target_cpu >= 0 && ((SYS_RUN_LEVEL & RLF_ADAM_SERVER) ||
      target_cpu != cpu->num || CurrentTask() != cpu->seth_task))
    return SpawnQueCpp(fp_start_addr,data,task_name,target_cpu,parent,stk_size,
                      flags);
  if (!parent)
    parent = cpu->seth_task;
  if (!TaskValidateCpp(parent))
    return nullptr;
  auto *task = reinterpret_cast<CTask *>(CAlloc(sizeof(CTask), adam_task->code_heap));
  if (!task)
    return nullptr;
  task->task_signature = TASK_SIGNATURE_VAL;
  task->parent_task = parent;
  task->gs = cpu;
  task->code_heap = HeapCtrlInit(task, SYS_CODE_BP);
  task->data_heap = SYS_DATA_BP ? HeapCtrlInit(task, SYS_DATA_BP) : task->code_heap;
  if (!task->code_heap || !task->data_heap || !TaskInitCpp(task, stk_size)) {
    TaskDel(task);
    return nullptr;
  }

  task->rip = fp_start_addr;
  auto *rsp = reinterpret_cast<uintptr_t *>(task->rsp);
  *--rsp = reinterpret_cast<uintptr_t>(data);
  *--rsp = reinterpret_cast<uintptr_t>(Exit);
  task->rsp = reinterpret_cast<uintptr_t>(rsp);
  if (!task_name)
    task_name = "Unnamed Task";
  size_t len = 0;
  while (len < sizeof(task->task_name) && task_name[len])
    ++len;
  MemCpy(task->task_name, task_name, len);
  MemCpy(task->task_title, task->task_name, len);
  task->title_src = TTS_TASK_NAME;

  bool attached;
  if (flags & JOBF_ADD_TO_QUE) {
    uint64_t rflags;
    asm volatile("pushfq; popq %0; cli" : "=r"(rflags) : : "memory");
    attached = TaskQueInsChild(task);
    if (attached)
      TaskQueInsCpp(task, nullptr);
    asm volatile("pushq %0; popfq" : : "r"(rflags) : "cc", "memory");
  } else {
    CMemLock lock(task_tree_flags);
    attached = TaskCanParent(parent);
    if (attached) {
      task->gs = parent->gs;
      task->hash_table->next = parent->hash_table;
    }
  }
  if (!attached) {
    TaskDel(task);
    return nullptr;
  }
  return task;
}

// Kernel/KernelA.HH: CPUf_DYING_TASK_QUE is distinct from CPUf_RAN_A_TASK.
constexpr int64_t CPUF_DYING_TASK_QUE = 1 << 1;

static void TaskDyingLock(CCPU *cpu)
{
  while (__atomic_fetch_or(&cpu->cpu_flags, CPUF_DYING_TASK_QUE, __ATOMIC_ACQUIRE) &
         CPUF_DYING_TASK_QUE)
    asm volatile("pause");
}

static void TaskDyingUnlock(CCPU *cpu)
{
  __atomic_fetch_and(&cpu->cpu_flags, ~CPUF_DYING_TASK_QUE, __ATOMIC_RELEASE);
}

extern "C" CTask *TaskEnd()
{
  auto *task = CurrentTask();
  if (task == sys_task_being_scrn_updated) {
    __atomic_fetch_or(&task->task_flags, TASKF_KILL_TASK, __ATOMIC_RELAXED);
    return task->next_task;
  }
  if (task->task_end_cb) {
    task->wake_jiffy = 0;
    __atomic_fetch_and(&task->task_flags, ~TASKF_KILL_TASK, __ATOMIC_RELAXED);
    TaskRstAwaitingMsgCpp(task);
    SuspendCpp(task, false);
    task->rip = reinterpret_cast<uintptr_t>(task->task_end_cb);
    task->task_end_cb = nullptr;
    return task;
  }

  auto *parent = task->parent_task;
  if (parent && parent->popup_task == task) {
    parent->popup_task = nullptr;
    KillTask(parent, false);
    return parent;
  }

  DrvsReleaseCpp();
  BlkDevsReleaseCpp();
  auto *child_head = reinterpret_cast<CTask *>(
      reinterpret_cast<uintptr_t>(&task->next_child_task) -
      offsetof(CTask, next_sibling_task));
  CTaskEnding ending{nullptr, nullptr, task};
  {
    CMemLock lock(task_tree_flags);
    if (task->next_child_task != child_head) {
      for (auto *child = task->next_child_task; child != child_head;
           child = child->next_sibling_task)
        __atomic_fetch_or(&child->task_flags, TASKF_KILL_TASK, __ATOMIC_RELAXED);
      return task->next_task;
    }
    QueIns(ending, *task_ending.last);
  }

  if (__atomic_fetch_and(&task->display_flags, ~DISPLAYF_SHOW,
                         __ATOMIC_RELAXED) &
      DISPLAYF_SHOW)
    __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1,
                      __ATOMIC_RELAXED);

  CTask *next;
  TaskLock(task);
  {
    CMemLock jobs_lock(reinterpret_cast<uint64_t &>(task->srv_ctrl.flags));
    JobQueDel(reinterpret_cast<CJob *>(&task->srv_ctrl.next_waiting));
    JobQueDel(reinterpret_cast<CJob *>(&task->srv_ctrl.next_done));
    if (IsRawCpp())
      VGAFlush();

    if (sys_focus_task == task) {
      if (!CurrentCPU()->num)
        SingleUserCpp(false);
      sys_focus_task = nullptr;
      const auto set_palette = fp_set_std_palette;
      if (set_palette == reinterpret_cast<uintptr_t>(PaletteSetStdHC))
        PaletteSetStdCpp();
      else if (set_palette)
        CallHolyC0(reinterpret_cast<const uint8_t *>(set_palette));
    }

    {
      CMemLock lock(task_tree_flags);
      __atomic_store_n(&task->task_signature, 0, __ATOMIC_RELEASE);
      task->last_input_filter_task->next_input_filter_task =
          task->next_input_filter_task;
      task->next_input_filter_task->last_input_filter_task =
          task->last_input_filter_task;
      task->last_sibling_task->next_sibling_task = task->next_sibling_task;
      task->next_sibling_task->last_sibling_task = task->last_sibling_task;
      QueRem(ending);
    }
    next = task->next_task;
    TaskQueRemCpp(task);
  }
  TaskUnlock(task);

  task->wake_jiffy = __atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED) + DYING_JIFFIES;
  auto *cpu = CurrentCPU();
  TaskDyingLock(cpu);
  QueIns(*reinterpret_cast<CTaskDying *>(task), *cpu->last_dying);
  TaskDyingUnlock(cpu);
  return next;
}

extern "C" void TaskKillDying()
{
  auto *cpu = CurrentCPU();
  auto now = int64_t(__atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED));
  if (cpu->kill_jiffy >= now)
    return;
  const auto flags = GetRFlags();
  asm volatile("cli" ::: "memory");
  TaskDyingLock(cpu);
  auto *head = reinterpret_cast<CTaskDying *>(&cpu->next_dying);
  while (cpu->next_dying != head && cpu->next_dying->wake_jiffy < now) {
    auto *task = cpu->next_dying;
    QueRem(*task);
    TaskDel(reinterpret_cast<CTask *>(task));
  }
  TaskDyingUnlock(cpu);
  cpu->kill_jiffy = now + DYING_JIFFIES;
  SetRFlags(flags);
}

extern "C" [[noreturn]] void TaskInitFailed()
{
  SerialPutS("UnholyOS: Out of memory starting Adam\r\n");
  for (;;)
    asm volatile("hlt");
}
