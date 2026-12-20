// Break delivery in Terry A. Davis's Kernel/KExcept.HC and Kernel/Sched.HC.
I64 rb_ready,rb_result;

U0 RBChild(U8 *shift)
{
  I64 ch,sc;
  if (shift)
    LBts(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC);
  try {
    Fs->wake_jiffy=cnts.jiffies+10*JIFFY_FREQ;
    LBts(&Fs->task_flags,TASKf_AWAITING_MSG);
    rb_ready=Fs->wake_jiffy;
    Yield;
    if (shift && ScanMsg(&ch,&sc,1<<MSG_KEY_DOWN)==MSG_KEY_DOWN &&
          ch==CH_SHIFT_ESC && sc==0x20100000201)
      rb_result=8;
  } catch {
    if (!shift && Fs->except_ch=='Break')
      rb_result=8;
    Fs->catch_except=TRUE;
  }
}

I64 RBDelivery(I64 shift,Bool ctrl)
{
  I64 bits=0,limit=cnts.jiffies+5*JIFFY_FREQ;
  CTask *task,*focus;
  rb_ready=rb_result=0;
  task=Spawn(&RBChild,shift,"Parked child",-1,Fs);
  if (!task) return 0;
  while (!rb_ready && cnts.jiffies<limit) Yield;
  if (rb_ready) {
    LBts(&task->task_flags,TASKf_SUSPENDED);
    if (ctrl) {
      focus=sys_focus_task;
      LBtr(&task->win_inhibit,WIf_SELF_FOCUS);
      sys_focus_task=task;
      (*keydev.fp_ctrl_alt_cbs[2])(0);
      Yield;
      sys_focus_task=focus;
      if (!Bt(sys_ctrl_alt_flags,CTRL_ALT_C)) bits|=1;
      if (task->rip==&Break) bits|=2;
    } else {
      if (BreakLock(task) && !BreakLock(task)) bits|=1;
      if (shift) LBtr(&task->task_flags,TASKf_BREAK_LOCKED);
      LBts(&task->task_flags,TASKf_PENDING_BREAK);
      if (BreakUnlock(task)==!shift &&
            !Bt(&task->task_flags,TASKf_BREAK_LOCKED) &&
            !Bt(&task->task_flags,TASKf_PENDING_BREAK)) bits|=2;
    }
    if (task->rip==&Break) {
      if (ctrl && !shift) {
        if (!task->wake_jiffy && !Bt(&task->task_flags,TASKf_AWAITING_MSG))
          bits|=4;
      } else if (task->wake_jiffy==rb_ready &&
            Bt(&task->task_flags,TASKf_AWAITING_MSG)) bits|=4;
    }
    task->wake_jiffy=0;
    TaskRstAwaitingMsg(task);
    LBtr(&task->task_flags,TASKf_SUSPENDED);
    while (TaskValidate(task) && cnts.jiffies<limit) Yield;
  }
  if (TaskValidate(task)) Kill(task);
  return bits|rb_result;
}

U0 RemoteBreakProbe()
{
  I64 bits=RBDelivery(0,FALSE);
  bits|=RBDelivery(1,FALSE)<<4;
  bits|=RBDelivery(0,TRUE)<<8;
  bits|=RBDelivery(1,TRUE)<<12;
  "Remote break %X DONE\n",bits;
}

RemoteBreakProbe;
