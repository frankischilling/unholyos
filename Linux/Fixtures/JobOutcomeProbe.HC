// Check JobRunOne's assignment to CJob.res in Terry A. Davis's Kernel/Job.HC.
I64 OutcomeThrow(U8 *)
{
  throw('JobCall',TRUE);
  return -1;
}

Bool OutcomeRun(U8 *src,I64 expected,Bool master)
{
  CJobCtrl ctrl;
  CJob *job=CAlloc(sizeof(CJob));
  U0 (*init)(CJobCtrl *);
  I64 (*run)(I64,CJobCtrl *);
  I64 flags=GetRFlags,res,action;
  Bool okay;
  init=&JobCtrlInit;
  run=&JobRunOne;
  (*init)(&ctrl);
  job->ctrl=&ctrl;
  job->res=0x123456789;
  if (master)
    job->master_task=Fs;
  if (src) {
    job->job_code=JOBT_EXE_STR;
    job->aux_str=StrNew(src);
  } else {
    job->job_code=JOBT_CALL;
    job->addr=&OutcomeThrow;
  }
  QueIns(job,ctrl.last_waiting);
  CLI
  LBts(&ctrl.flags,JOBCf_LOCKED);
  action=(*run)(flags,&ctrl);
  okay=action==1 && !(GetRFlags&0x200) && !ctrl.flags &&
      Bt(&job->flags,JOBf_DONE) && Bt(&job->flags,JOBf_DISPATCHED) &&
      job->res==expected;
  SetRFlags(flags);
  if (!JobResScan(job,&res) || res!=expected)
    return FALSE;
  return okay;
}

U0 JobOutcomeProbe()
{
  I64 bits=0;
  if (OutcomeRun("6*7;",42,FALSE)) bits|=1;
  if (OutcomeRun(NULL,0x123456789,TRUE)) bits|=2;
  if (OutcomeRun("throw('Break',TRUE);",0,FALSE)) bits|=4;
  if (OutcomeRun("throw('Compiler',TRUE);",0,TRUE)) bits|=8;
  if (OutcomeRun("throw('JobTag',TRUE);",0x123456789,FALSE)) bits|=16;
  if (OutcomeRun("17;throw('JobTag',TRUE);",0x123456789,TRUE)) bits|=32;
  if (OutcomeRun("40+2;",42,TRUE)) bits|=64;
  "Job outcome %X DONE\n",bits;
}

JobOutcomeProbe;
