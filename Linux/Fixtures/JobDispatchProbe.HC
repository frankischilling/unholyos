// Private queue using the entry points in Terry A. Davis's Kernel/Job.HC.
I64 DispatchCheck(U8 *arg)
{
  CJob *job=arg;
  if (!job)
    return 0x10000002A;
  if (Bt(&job->ctrl->flags,JOBCf_LOCKED) ||
      !Bt(&job->flags,JOBf_DISPATCHED) || Bt(&job->flags,JOBf_DONE) ||
      Bt(&Fs->task_flags,TASKf_IDLE) || job->ctrl->next_waiting==job)
    return -1;
  return job->aux1+(GetRFlags&0x200);
}

U0 JobDispatchProbe()
{
  CJobCtrl ctrl;
  CJob *waiting=&ctrl.next_waiting,*done=&ctrl.next_done;
  CJob *a=CAlloc(sizeof(CJob)),*b=CAlloc(sizeof(CJob));
  U0 (*init)(CJobCtrl *),(*purge)(CJob *);
  I64 (*run)(I64,CJobCtrl *),flags=GetRFlags,bits=0,res;
  U8 *stk=GetRSP;
  init=&JobCtrlInit;
  purge=&JobQueDel;
  run=&JobRunOne;
  MemSet(&ctrl,0xFF,sizeof(CJobCtrl));
  (*init)(&ctrl);
  if (!ctrl.flags && ctrl.next_waiting==waiting && ctrl.last_waiting==waiting &&
      ctrl.next_done==done && ctrl.last_done==done)
    bits|=1;
  a->ctrl=b->ctrl=&ctrl;
  a->job_code=JOBT_MSG;
  b->job_code=JOBT_CALL;
  a->addr=&DispatchCheck;
  b->addr=a->addr;
  if ((*b->addr)(NULL)==0x10000002A && offset(CJob.addr)==0x30 &&
      offset(CJob.fun_arg)==0x38 && sizeof(CJob)==0x70)
    bits|=128;
  a->fun_arg=a;
  b->fun_arg=b;
  a->aux1=42;
  b->aux1=43;
  b->flags=1<<JOBf_EXIT_ON_COMPLETE;
  QueIns(a,ctrl.last_waiting);
  QueIns(b,ctrl.last_waiting);
  CLI
  LBts(&ctrl.flags,JOBCf_LOCKED);
  if (!(*run)(flags,&ctrl) && Bt(&ctrl.flags,JOBCf_LOCKED) &&
      ctrl.next_waiting==a && a->next==b && !a->flags)
    bits|=2;
  a->job_code=JOBT_CALL;
  if ((*run)(flags|0x200,&ctrl)==1 && !ctrl.flags && !(GetRFlags&0x200) &&
      ctrl.next_waiting==b && ctrl.next_done==a && a->res==554)
    bits|=4;
  LBts(&ctrl.flags,JOBCf_LOCKED);
  if ((*run)(flags&~0x200,&ctrl)==2 && !ctrl.flags &&
      ctrl.next_waiting==waiting && ctrl.last_done==b && a->next==b &&
      b->last==a && b->res==43 && Bt(&b->flags,JOBf_DONE))
    bits|=8;
  SetRFlags(flags);
  if (JobResScan(b,&res) && res==43 && ctrl.last_done==a &&
      JobResScan(a,&res) && res==554 && ctrl.next_done==done)
    bits|=16;
  a=CAlloc(sizeof(CJob));
  a->ctrl=&ctrl;
  a->job_code=JOBT_EXE_STR;
  a->aux_str=StrNew("6*7;");
  a->master_task=Fs;
  QueIns(a,waiting);
  LBts(&ctrl.flags,JOBCf_LOCKED);
  if ((*run)(flags,&ctrl)==1 && !ctrl.flags && ctrl.next_done==done &&
      JobResScan(a,&res) && res==42)
    bits|=32;
  a=CAlloc(sizeof(CJob));
  a->ctrl=&ctrl;
  a->addr=&DispatchCheck;
  a->fun_arg=a;
  a->job_code=JOBT_CALL;
  a->flags=1<<JOBf_FREE_ON_COMPLETE;
  QueIns(a,waiting);
  LBts(&ctrl.flags,JOBCf_LOCKED);
  if ((*run)(flags,&ctrl)==1 && !ctrl.flags &&
      ctrl.next_waiting==waiting && ctrl.next_done==done)
    bits|=256;
  a=CAlloc(sizeof(CJob));
  a->aux_str=StrNew("queued");
  QueIns(a,waiting);
  QueIns(CAlloc(sizeof(CJob)),a);
  (*purge)(waiting);
  (*purge)(done);
  if (ctrl.next_waiting==waiting && ctrl.last_waiting==waiting &&
      ctrl.next_done==done && ctrl.last_done==done && GetRSP==stk &&
      !((GetRFlags^flags)&0x200))
    bits|=64;
  "Job dispatch %X DONE\n",bits;
}

JobDispatchProbe;
