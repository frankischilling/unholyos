// Terry A. Davis's Kernel/MultiProc.HC::Core0StartMP, after MPHalt.
I64 restart_busy,restart_unexpected;

I64 RestartWorker(I64 n)
{
  if (Gs==&cpu_structs[n] && Gs->num==n && Gs->seth_task==Fs &&
      Fs->gs==Gs && Gs->idle_task->gs==cpu_structs)
    return n+100;
  return -1;
}

Bool RestartJobs()
{
  I64 i;
  for (i=1;i<mp_cnt;i++)
    if (JobResGet(JobQue(&RestartWorker,i,i,0))!=i+100)
      return FALSE;
  return TRUE;
}

I64 RestartHold(U8 *)
{
  CLI
  while (TRUE)
    restart_busy++;
  return 0;
}

I64 RestartPending(U8 *)
{
  restart_unexpected++;
  return 0;
}

U0 MultiProcRestartProbe()
{
  CCPU *base=cpu_structs;
  CTask *idle=Gs->idle_task,*seth=Gs->seth_task,*old=NULL;
  CJob *done,*waiting;
  CJobCtrl *ctrl;
  I64 flags=GetRFlags,count,i,bits=0,deadline,before[MP_PROCESSORS_NUM];
  Bool queued=FALSE;
  restart_busy=restart_unexpected=0;
  if (mp_cnt==1 && !Gs->num) bits|=1;
  Core0StartMP;
  count=mp_cnt;
  if (base==cpu_structs && base==Gs && Fs->gs==base &&
      !((flags^GetRFlags)&0x200)) bits|=2;
  if (RestartJobs) bits|=4;
  if (count>1) {
    old=cpu_structs[1].seth_task;
    ctrl=&old->srv_ctrl;
    done=JobQue(&RestartWorker,1,1,0);
    JobQue(&RestartHold,NULL,1);
    deadline=cnts.jiffies+2000;
    while (!restart_busy && cnts.jiffies<deadline)
      Yield;
    waiting=JobQue(&RestartPending,NULL,1,0);
    queued=restart_busy && ctrl->next_done==done && ctrl->next_waiting==waiting;
  }
  CLI
  Core0StartMP;
  if (!(GetRFlags&0x200)) bits|=8;
  SetRFlags(flags);
  if (count==mp_cnt && base==cpu_structs && Gs==base && Fs->gs==base &&
      Gs->seth_task==seth && Gs->idle_task==idle) bits|=16;
  if (count==1 || queued && !restart_unexpected && old!=cpu_structs[1].seth_task &&
      ctrl->next_done==&ctrl->next_done && ctrl->last_done==&ctrl->next_done &&
      ctrl->next_waiting==ctrl && ctrl->last_waiting==ctrl) bits|=32;
  if (RestartJobs) bits|=64;
  for (i=0;i<mp_cnt;i++)
    before[i]=cpu_structs[i].total_jiffies;
  Sleep(50);
  for (i=0;i<mp_cnt;i++)
    if (cpu_structs[i].total_jiffies<=before[i]) break;
  if (i==mp_cnt) bits|=128;
  "MP restart %d %X DONE\n",mp_cnt,bits;
}

MultiProcRestartProbe;
