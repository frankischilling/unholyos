// Detached tasks and stacks from Terry A. Davis's Kernel/KTask.HC.

I64 tl_code[4];

U0 TLCallback()
{
}

Bool TLEnd()
{
  I64 (*finish)(),rip,wake,flags;
  Bool ok;
  U8 *cb;
  finish=&TaskEnd;
  PUSHFD
  CLI
  cb=Fs->task_end_cb;
  rip=Fs->rip;
  wake=Fs->wake_jiffy;
  flags=Fs->task_flags;
  Fs->task_end_cb=&TLCallback;
  Fs->wake_jiffy=cnts.jiffies+1000;
  LBts(&Fs->task_flags,TASKf_KILL_TASK);
  LBts(&Fs->task_flags,TASKf_SUSPENDED);
  LBts(&Fs->task_flags,TASKf_AWAITING_MSG);
  ok=(*finish)()==Fs && !Fs->task_end_cb && Fs->rip==&TLCallback &&
        !Fs->wake_jiffy && !Bt(&Fs->task_flags,TASKf_KILL_TASK) &&
        !Bt(&Fs->task_flags,TASKf_SUSPENDED) &&
        !Bt(&Fs->task_flags,TASKf_AWAITING_MSG);
  Fs->task_end_cb=cb;
  Fs->rip=rip;
  Fs->wake_jiffy=wake;
  Fs->task_flags=flags;
  POPFD
  return ok;
}

Bool TLExport(U8 *name,I64 code)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!e || e->val!=code || !(e->type&HTF_IMM))
    return FALSE;
  return !HashFind(name,Fs->hash_table,HTT_FUN);
}

U0 TaskLifetimeRun()
{
  I64 (*init)(CTask *task,I64 stk_size);
  U0 (*drop)(CTask *task);
  CTaskStk *(*new_stk)(I64 stk_size,CTask *task),*stk;
  CTask *task;
  CCPU local;
  I64 bits=0;
  tl_code[0]=&TaskInit;
  tl_code[1]=&TaskDel;
  tl_code[2]=&TaskStkNew;
  tl_code[3]=&TaskEnd;
  if (TLExport("TaskInit",tl_code[0])) bits|=1;
  if (TLExport("TaskDel",tl_code[1])) bits|=2;
  if (TLExport("TaskStkNew",tl_code[2])) bits|=4;
  if (TLExport("TaskEnd",tl_code[3])) bits|=512;
  if (TLEnd) bits|=1024;

  init=tl_code[0];
  drop=tl_code[1];
  new_stk=tl_code[2];

  task=CAlloc(sizeof(CTask),adam_task->code_heap);
  task->task_signature=Fs->task_signature;
  task->gs=Gs;
  task->code_heap=HeapCtrlInit(,task,sys_code_bp);
  if (sys_data_bp)
    task->data_heap=HeapCtrlInit(,task,sys_data_bp);
  else
    task->data_heap=task->code_heap;
  if ((*init)(task,0x4800)==task && TaskValidate(task) &&
        task->addr==task && task->task_num>Fs->task_num) bits|=8;
  if (task->next_task==task && task->last_task==task &&
        task->next_input_filter_task==task && task->last_input_filter_task==task &&
        task->next_child_task==task->last_child_task &&
        &task->next_child_task->next_sibling_task==&task->next_child_task) bits|=16;
  if (task->rflags==RFLAGG_NORMAL && task->win_inhibit==WIG_TASK_DFT &&
        task->text_attr==0xF1 && task->win_left==1 && task->win_top==13) bits|=32;
  stk=task->stk;
  if (stk && !stk->next_stk && !stk->stk_ptr && stk->stk_size>=0x4800 &&
        task->rsp==(&stk->stk_base)(U8 *)+stk->stk_size) bits|=64;
  stk=(*new_stk)(0x1235,task);
  if (stk && !stk->next_stk && !stk->stk_ptr &&
        stk->stk_size==MSize(stk)-offset(CTaskStk.stk_base) &&
        stk->stk_size>=0x1235 && stk!=task->stk) bits|=128;
  Free(stk);
  (*drop)(task);
  task=Spawn(NULL,NULL,"Detached",-1,Fs,0,0);
  if (task && TaskValidate(task) && task->next_task==task &&
        task->parent_task==Fs && task->hash_table->next==Fs->hash_table &&
        task->stk->stk_size>=MEM_DFT_STK) bits|=256;
  if (task) {
    local.seth_task=task;
    task->gs=&local;
    if (Kill(task,FALSE) && Bt(&task->task_flags,TASKf_KILL_TASK))
      bits|=2048;
    task->gs=Gs;
    (*drop)(task);
  }
  "Task lifetime %X DONE\n",bits;
  "TLADDR %X %X %X\n",tl_code,&mp_cnt,Fs;
}
