// Initial stack and one-shot task_end_cb in Terry A. Davis's Kernel/KTask.HC.
I64 te_mode,te_body,te_callback;
CTask *te_child;

U0 TEFinish()
{
  I64 *bp=GetRBP,*saved=Fs->rbp;
  Bool ok=TRUE;
  if (te_mode<2) {
    ok=saved && saved==Fs->rsp && *bp==saved && ChkOnStk(saved,Fs);
    if (ok && !te_mode)
      ok=!*saved && !Caller(1) && saved+1==(&Fs->stk->stk_base)(U8 *)+Fs->stk->stk_size;
    else if (ok)
      ok=*saved && Caller(1)==*saved && Caller(2)==saved[1] && Caller(3)==&Exit;
  }
  if (ok && Fs==te_child && !Fs->task_end_cb && !Fs->wake_jiffy &&
      !Bt(&Fs->task_flags,TASKf_KILL_TASK) &&
      !Bt(&Fs->task_flags,TASKf_AWAITING_MSG) && !IsSuspended)
    te_callback++;
  Exit;
}

U0 TEChild(U8 *arg)
{
  if (arg==&te_mode && Fs==te_child && TaskValidate(Fs))
    te_body++;
  Fs->task_end_cb=&TEFinish;
  if (te_mode==1)
    Exit;
  if (te_mode==2) {
    Suspend;
    Yield;
    te_body=-1;
  }
}

I64 TEFrame(CTask *task,CTask *parent)
{
  I64 *sp=task->rsp,bits=0;
  if (task->rip==&TEChild && task->parent_task==parent &&
      task->gs==parent->gs && task->hash_table->next==parent->hash_table)
    bits|=1;
  if (sp+2==(&task->stk->stk_base)(U8 *)+task->stk->stk_size &&
      sp[1]==&te_mode)
    bits|=2;
  if (sp[0]==&Exit)
    bits|=4;
  return bits;
}

U0 TECheck(I64 *result)
{
  I64 bits=0,deadline,i;
  U0 (*drop)(CTask *task);
  CTask *task;
  drop=&TaskDel;
  task=Spawn(&TEChild,&te_mode,"Exit frame",-1,Fs,0x5800,0);
  if (task) {
    bits=TEFrame(task,Fs);
    (*drop)(task);
  }
  task=SpawnQue(&TEChild,&te_mode,"Seth frame",mp_cnt-1,,0x6800,0);
  if (task) {
    bits|=TEFrame(task,cpu_structs[mp_cnt-1].seth_task)<<3;
    (*drop)(task);
  }
  for (i=0;i<3;i++) {
    te_body=te_callback=0;
    te_mode=i;
    PUSHFD
    CLI
    te_child=Spawn(&TEChild,&te_mode,"Exit callback",-1,Fs);
    POPFD
    if (!te_child) break;
    deadline=cnts.jiffies+2000;
    if (i==2) {
      while (TaskValidate(te_child) && !IsSuspended(te_child) &&
             cnts.jiffies<deadline) Yield;
      if (IsSuspended(te_child))
        Kill(te_child,FALSE);
    }
    while (TaskValidate(te_child) && cnts.jiffies<deadline) Yield;
    if (TaskValidate(te_child)) {
      Kill(te_child);
      break;
    }
    if (te_body==1 && te_callback==1)
      bits|=64<<i;
  }
  *result=bits;
}

U0 TaskExitProbe()
{
  I64 bits=0;
  CTask *w;
  if (Fs==adam_task) {
    // During StartOS, Adam must service the SpawnQue request itself.
    w=Spawn(&TECheck,&bits,"Exit checks",-1,Fs);
    while (TaskValidate(w)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      FlushMsgs;
      JobsHndlr(GetRFlags);
    }
  } else
    TECheck(&bits);
  "Exit frames %X DONE\n",bits;
}

TaskExitProbe;
