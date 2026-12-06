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
  "Timer profiler %X DONE\n",checks|TPPSleepCheck;
}

TimerProfilerProbe;
