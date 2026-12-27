I64 tpp_hits,tpp_idle,tpp_saved,tpp_interrupts;
I64 tpp_ret,tpp_sleep_phase;
Bool tpp_sleep_idle;
CTask *tpp_owner;

Bool TPPSavedCaller(CTask *task)
{
  I64 ip=task->rip,rsp=task->rsp;
  // TaskCaller resolves the scheduler's _RET frame using the saved stack.
  if (ip && ip==tpp_ret) {
    if (!ChkOnStk(rsp,task) || !ChkOnStk(rsp+7,task))
      return FALSE;
    ip=*rsp(I64 *);
  }
  return ip && TaskCaller(task,0,TRUE)==ip;
}

U0 TPPOnTick(CTask *task)
{
  if (GetRFlags&0x200)
    tpp_interrupts++;
  if (task==Gs->idle_task)
    tpp_idle++;
  if (task==tpp_owner) {
    tpp_hits++;
    if (TPPSavedCaller(task))
      tpp_saved++;
  }
}

U0 TPPSleepWorker(U8 *)
{
  LBts(&Fs->task_flags,TASKf_IDLE);
  tpp_sleep_phase=1;
  SleepUntil(cnts.jiffies+JIFFY_FREQ/8);
  tpp_sleep_idle=Bt(&Fs->task_flags,TASKf_IDLE);
  LBtr(&Fs->task_flags,TASKf_IDLE);
  tpp_sleep_phase=2;
}

I64 TPPSleepCheck()
{
  CTask *child;
  I64 deadline=cnts.jiffies+2*JIFFY_FREQ,checks=0;

  tpp_sleep_phase=0;
  tpp_sleep_idle=FALSE;
  child=Spawn(&TPPSleepWorker,NULL,"Timer sleep probe",Gs->num,Fs);
  if (!child)
    return 0;
  while (!tpp_sleep_phase && cnts.jiffies<deadline)
    Yield;
  if (tpp_sleep_phase==1 && child->wake_jiffy>cnts.jiffies) {
    if (tpp_ret && child->rip==tpp_ret && TPPSavedCaller(child))
      checks|=64;
    if (TaskMsg(child,NULL,MSG_NULL,0,0,0) &&
        !Bt(&child->task_flags,TASKf_IDLE)) {
      while (tpp_sleep_phase==1 && cnts.jiffies<deadline)
        Yield;
      if (tpp_sleep_phase==2 && tpp_sleep_idle)
        checks|=128;
    }
  }
  if (TaskValidate(child))
    Kill(child);
  return checks;
}

// KInts.HC follows GS:CCPU.addr for the counters and callback. Keep
// the real CPU pointer in a local until the software tick returns.
I64 tpp_tick_hits,tpp_wake;
CTask *tpp_tick_task;
U0 TPPOneTick(CTask *task)
{
  if (task==tpp_tick_task && !(GetRFlags&0x200))
    tpp_tick_hits++;
}

I64 TPPCpuPointer()
{
  CCPU *cpu=Gs,copy;
  I64 checks=0,flags=GetRFlags,total,idle,old;
  tpp_tick_task=Fs;
  tpp_tick_hits=0;
  CLI
  MemCpy(&copy,cpu,sizeof(CCPU));
  total=copy.total_jiffies;
  idle=copy.idle_pt_hits;
  copy.profiler_timer_irq=&TPPOneTick;
  old=LBts(&tpp_tick_task->task_flags,TASKf_IDLE);
  cpu->addr=&copy;
  INT 0x20
  cpu->addr=cpu;
  if (!old) LBtr(&tpp_tick_task->task_flags,TASKf_IDLE);
  if (copy.total_jiffies==total+1 && cpu->total_jiffies==total) checks|=1;
  if (copy.idle_pt_hits==idle+1 && cpu->idle_pt_hits==idle) checks|=2;
  if (tpp_tick_hits==1) checks|=4;
  if (!(GetRFlags&0x200) && Fs==tpp_tick_task && Gs==cpu) checks|=8;
  SetRFlags(flags);
  return checks;
}

U0 TPPWakeTask(CTask *task)
{
  while (!tpp_wake) Yield;
  if (tpp_wake==1) {
    task->wake_jiffy=0;
    tpp_wake=2;
  }
}

// A tick must recheck the interrupted task's wake time. The child
// clears it so this test does not depend on the clock speed.
I64 TPPReady()
{
  CTask *child,*task=Fs;
  I64 flags=GetRFlags,old=task->wake_jiffy,checks=0;

  tpp_wake=0;
  child=Spawn(&TPPWakeTask,task,"Timer wake",Gs->num,task);
  if (!child) return 0;
  CLI
  task->wake_jiffy=cnts.jiffies+JIFFY_FREQ;
  tpp_wake=1;
  INT 0x20
  if (tpp_wake==2 && !task->wake_jiffy) checks|=16;
  if (Fs==task && !(GetRFlags&0x200)) checks|=32;
  task->wake_jiffy=old;
  tpp_wake=3;
  SetRFlags(flags);
  if (TaskValidate(child)) Kill(child);
  return checks;
}

// A queued Ctrl-Alt-C reaches the focused task without an explicit
// Yield. A locked task defers it until BreakUnlock.
I64 TPPBreakTick()
{
  CTask *task=Fs,*focus;
  I64 flags=GetRFlags,checks=0;
  Bool pending,locked,inhibit,ctrl;

  CLI
  focus=sys_focus_task;
  sys_focus_task=task;
  inhibit=LBtr(&task->win_inhibit,WIf_SELF_FOCUS);
  pending=LBtr(&task->task_flags,TASKf_PENDING_BREAK);
  locked=LBts(&task->task_flags,TASKf_BREAK_LOCKED);
  ctrl=LBts(sys_ctrl_alt_flags,CTRL_ALT_C);
  INT 0x20
  if (!Bt(sys_ctrl_alt_flags,CTRL_ALT_C) && !Bt(&task->task_flags,TASKf_BREAK_LOCKED))
    checks|=64;
  if (Bt(&task->task_flags,TASKf_PENDING_BREAK) && Fs==task && !(GetRFlags&0x200))
    checks|=128;
  LBEqu(sys_ctrl_alt_flags,CTRL_ALT_C,ctrl);
  LBEqu(&task->task_flags,TASKf_BREAK_LOCKED,locked);
  LBEqu(&task->task_flags,TASKf_PENDING_BREAK,pending);
  LBEqu(&task->win_inhibit,WIf_SELF_FOCUS,inhibit);
  sys_focus_task=focus;
  SetRFlags(flags);
  return checks;
}

U0 TimerProfilerProbe()
{
  I64 flags=GetRFlags,checks=0,hits,idle,old_hook=Gs->profiler_timer_irq;
  CHash *ret=HashFind("_RET",Fs->hash_table,HTT_EXPORT_SYS_SYM);

  tpp_owner=Fs;
  tpp_ret=0;
  if (ret)
    tpp_ret=HashVal(ret);
  tpp_hits=tpp_idle=tpp_saved=tpp_interrupts=0;
  CLI
  Gs->profiler_timer_irq=&TPPOnTick;
  SetRFlags(flags);
  Busy(150000);
  Sleep(200);
  CLI
  Gs->profiler_timer_irq=old_hook;
  hits=tpp_hits;
  idle=tpp_idle;
  SetRFlags(flags);
  if (hits)
    checks|=1;
  if (idle)
    checks|=2;
  if (hits && tpp_saved==hits)
    checks|=4;
  if ((GetRFlags&0x200)==(flags&0x200))
    checks|=8;
  if (!tpp_interrupts)
    checks|=16;
  Busy(30000);
  if (hits==tpp_hits && idle==tpp_idle && Gs->profiler_timer_irq==old_hook)
    checks|=32;
  checks|=TPPSleepCheck;
  checks|=TPPCpuPointer<<8;
  checks|=TPPReady<<8;
  checks|=TPPBreakTick<<8;
  "Timer profiler %X DONE\n",checks;
}

TimerProfilerProbe;
