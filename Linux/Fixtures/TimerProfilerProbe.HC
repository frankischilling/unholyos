I64 tpp_hits,tpp_idle,tpp_saved,tpp_interrupts;
CTask *tpp_owner;

U0 TPPOnTick(CTask *task)
{
  if (GetRFlags&0x200)
    tpp_interrupts++;
  if (task==Gs->idle_task)
    tpp_idle++;
  if (task==tpp_owner) {
    tpp_hits++;
    if (task->rip && TaskCaller(task,0,TRUE)==task->rip)
      tpp_saved++;
  }
}

U0 TimerProfilerProbe()
{
  I64 flags=GetRFlags,checks=0,hits,idle,old_hook=Gs->profiler_timer_irq;

  tpp_owner=Fs;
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
  "Timer profiler %X DONE\n",checks;
}

TimerProfilerProbe;
