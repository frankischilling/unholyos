// Kernel/Job.HC yields when a completed job has no master and Seth's
// done queue is locked. Check that another CPU 1 task can run meanwhile.
I64 jr_gate;
CJob *jr_job;

U0 ResultObserver(U8 *)
{
  while (!Bt(&jr_gate,1))
    Yield;
  while (jr_job->res!=42)
    Yield;
  if (!Bt(&jr_job->flags,JOBf_DONE) &&
      Bt(&jr_job->ctrl->flags,JOBCf_LOCKED) && Gs->num==1)
    LBts(&jr_gate,2);
  while (TRUE)
    Yield;
}

I64 LockedResult(U8 *)
{
  LBts(&jr_gate,0);
  while (!Bt(&jr_gate,1))
    Yield;
  return 42;
}

U0 JobResultRun()
{
  CJobCtrl *ctrl=&cpu_structs[1].seth_task->srv_ctrl;
  CTask *observer;
  I64 deadline,mask=0;
  jr_gate=0;
  observer=Spawn(&ResultObserver,,"Result observer",1);
  jr_job=JobQue(&LockedResult,,1,0);
  while (!Bt(&jr_gate,0))
    Yield;
  while (LBts(&ctrl->flags,JOBCf_LOCKED))
    Yield;
  if (Bt(&jr_job->flags,JOBf_DISPATCHED) && !jr_job->master_task)
    mask|=1;
  LBts(&jr_gate,1);
  deadline=cnts.jiffies+1000;
  while (!Bt(&jr_gate,2) && cnts.jiffies<deadline)
    Yield;
  if (Bt(&jr_gate,2))
    mask|=2;
  LBtr(&ctrl->flags,JOBCf_LOCKED);
  if (Kill(observer))
    mask|=4;
  if (JobResGet(jr_job)==42)
    mask|=8;
  "Job result %X DONE\n",mask;
}
