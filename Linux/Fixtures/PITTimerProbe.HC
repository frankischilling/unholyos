I64 pit_probe_phase,pit_probe_reading;

I64 PITHoldTimer(I64 span)
{
  I64 flags=GetRFlags,started,before,after;
  CLI
  while (LBts(&sys_semas[SEMA_SYS_TIMER],0))
    PAUSE
  before=cnts.timer;
  started=GetTSC;
  while (GetTSC-started<span)
    PAUSE
  after=cnts.timer;
  LBtr(&sys_semas[SEMA_SYS_TIMER],0);
  SetRFlags(flags);
  return after-before;
}

I64 PITReadOnAP(I64 unused)
{
  no_warn unused;
  LBts(&pit_probe_phase,0);
  while (!Bt(&pit_probe_phase,1))
    PAUSE
  LBts(&pit_probe_phase,2);
  pit_probe_reading=SysTimerRead;
  LBts(&pit_probe_phase,3);
  return Gs->num;
}

Bool PITReaderWaits(I64 span)
{
  CJob *job;
  I64 deadline,flags;
  Bool waited=FALSE;
  pit_probe_phase=0;
  pit_probe_reading=0;
  job=JobQue(&PITReadOnAP,0,1,0);
  if (!job)
    return FALSE;
  deadline=cnts.jiffies+1000;
  while (!Bt(&pit_probe_phase,0) && cnts.jiffies<deadline)
    Sleep(1);
  if (Bt(&pit_probe_phase,0)) {
    flags=GetRFlags;
    CLI
    while (LBts(&sys_semas[SEMA_SYS_TIMER],0))
      PAUSE
    LBts(&pit_probe_phase,1);
    deadline=GetTSC+cnts.time_stamp_freq/10;
    while (!Bt(&pit_probe_phase,2) && GetTSC<deadline)
      PAUSE
    deadline=GetTSC+span;
    while (Bt(&pit_probe_phase,2) && !Bt(&pit_probe_phase,3) &&
	GetTSC<deadline)
      PAUSE
    waited=Bt(&pit_probe_phase,2) && !Bt(&pit_probe_phase,3);
    LBtr(&sys_semas[SEMA_SYS_TIMER],0);
    SetRFlags(flags);
  } else
    LBts(&pit_probe_phase,1);
  return JobResGet(job)==1 && waited && pit_probe_reading>0;
}

U0 PITTimerProbe()
{
  I64 checks=0,flags=GetRFlags,value,span=cnts.time_stamp_freq/100;
  CJob *job;
  if (SysTimerRead>0 && !((GetRFlags^flags)&0x200))
    checks|=1;
  CLI
  value=SysTimerRead;
  if (value>0 && !(GetRFlags&0x200))
    checks|=2;
  SetRFlags(flags);
  if (mp_cnt>1 && span>0) {
    job=JobQue(&PITHoldTimer,span,1,0);
    if (job) {
      value=JobResGet(job);
      if (!value)
	checks|=4;
      else
	"PIT timer advanced %d during lock\n",value;
    }
    if (PITReaderWaits(span))
      checks|=8;
  }
  "PIT timer checks %X DONE\n",checks;
}

PITTimerProbe;
