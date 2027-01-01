// Ctrl-Alt-X dispatch in Terry A. Davis's Kernel/Sched.HC.
I64 fx_order,fx_end;

U0 FXChild(U8 *arg)
{
  fx_order=fx_order*10+*arg;
  Suspend;
  Yield;
}

U0 FXEnd()
{
  fx_end++;
  Exit;
}

U0 FocusExit()
{
  I64 flags=GetRFlags,bits=0,deadline;
  I64 (*top)(...);
  CTask *a,*b,*focus;
  U8 first=1,second=2;
  fx_order=fx_end=0;
  CLI
  a=Spawn(&FXChild,&first,"Next task",-1,Fs);
  b=Spawn(&FXChild,&second,"Old focus",-1,Fs);
  if (a && b) {
    focus=sys_focus_task;
    top=ext[EXT_WIN_TO_TOP];
    ext[EXT_WIN_TO_TOP]=NULL;
    TaskQueRem(a);
    TaskQueIns(a,Fs->next_task);
    Btr(&a->rflags,RFLAGf_INT);
    Btr(&b->rflags,RFLAGf_INT);
    Bts(&b->win_inhibit,WIf_SELF_FOCUS);
    sys_focus_task=b;
    LBts(sys_ctrl_alt_flags,CTRL_ALT_X);
    Yield;
    // B cannot be killed. It gets the next turn, ahead of A.
    if (fx_order==2 && IsSuspended(b)) bits|=1;
    if (TaskValidate(b) && !Bt(&b->task_flags,TASKf_KILL_TASK) &&
        !Bt(sys_ctrl_alt_flags,CTRL_ALT_X)) bits|=2;
    if (!(GetRFlags&0x200) && sys_focus_task!=b) bits|=4;

    // Put the two children immediately before Fs in B, A order.
    // A locked break returns to Fs without another trip past B.
    Suspend(a);
    TaskQueRem(a);
    TaskQueIns(a,Fs);
    Btr(&a->win_inhibit,WIf_SELF_FOCUS);
    Btr(&b->win_inhibit,WIf_SELF_FOCUS);
    Bts(&a->task_flags,TASKf_BREAK_LOCKED);
    Btr(&a->task_flags,TASKf_PENDING_BREAK);
    b->task_end_cb=&FXEnd;
    b->wake_jiffy=cnts.jiffies+1000;
    Bts(&b->task_flags,TASKf_AWAITING_MSG);
    sys_focus_task=b;
    LBts(sys_ctrl_alt_flags,CTRL_ALT_X);
    LBts(sys_ctrl_alt_flags,CTRL_ALT_C);
    Yield;
    if (sys_focus_task==a && Bt(&a->task_flags,TASKf_PENDING_BREAK) &&
        !Bt(&a->task_flags,TASKf_BREAK_LOCKED)) bits|=8;
    if (!b->task_end_cb && b->rip==&FXEnd && !fx_end) bits|=16;
    if (!b->wake_jiffy && !IsSuspended(b) &&
        !Bt(&b->task_flags,TASKf_AWAITING_MSG) &&
        !Bt(&b->task_flags,TASKf_KILL_TASK)) bits|=32;
    if (!(GetRFlags&0x200) && !Bt(sys_ctrl_alt_flags,CTRL_ALT_X) &&
        !Bt(sys_ctrl_alt_flags,CTRL_ALT_C)) bits|=64;
    Btr(&a->task_flags,TASKf_PENDING_BREAK);
    sys_focus_task=focus;
    ext[EXT_WIN_TO_TOP]=top;
  }
  SetRFlags(flags);
  if (a) Kill(a);
  deadline=cnts.jiffies+1000;
  while (TaskValidate(b) && cnts.jiffies<deadline) Yield;
  if (TaskValidate(b)) Kill(b);
  if (fx_end==1) bits|=128;
  "Focus exit %X DONE\n",bits;
}

// TaskEnd invokes the palette callback after clearing the focus.
CTask *exit_hook_task;
U8 *exit_hook_pc;
I64 exit_hook_bits;

U0 ExitPaletteHook()
{
  if (Fs!=exit_hook_task) return;
  exit_hook_pc=Caller(1);
  if (!sys_focus_task) exit_hook_bits|=1;
  if (Bt(&Fs->task_flags,TASKf_TASK_LOCK) && !(GetRFlags&0x200)) exit_hook_bits|=2;
  if (Fs->task_signature==TASK_SIGNATURE_VAL) exit_hook_bits|=4;
}

U0 ExitPaletteChild(U8 *)
{
  CLI
  exit_hook_task=Fs;
  sys_focus_task=Fs;
  fp_set_std_palette=&ExitPaletteHook;
  Exit;
}

U0 ExitPaletteFrame()
{
  U0 (*saved)();
  CTask *old=sys_focus_task,*task;
  CHash *h;
  I64 off,flags=GetRFlags;
  saved=fp_set_std_palette;
  exit_hook_bits=0;
  exit_hook_pc=NULL;
  CLI
  // The startup task is still running and cannot service a SpawnQue job.
  task=Spawn(&ExitPaletteChild,NULL,"Exit hook",-1,Fs);
  while (TaskValidate(task)) Yield;
  fp_set_std_palette=saved;
  sys_focus_task=old;
  SetRFlags(flags);
  if (exit_hook_pc && (h=FunSegFind(exit_hook_pc,&off)) && off>0 &&
      !StrCmp(h->str,"TaskEnd")) exit_hook_bits|=8;
  "Exit hook %X DONE\n",exit_hook_bits;
}

ExitPaletteFrame;
FocusExit;
