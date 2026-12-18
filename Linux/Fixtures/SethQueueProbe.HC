// Check the Seth queue in Terry A. Davis's Kernel/MultiProc.HC and Kernel/Job.HC.
I64 sq_order;

I64 SethValue(I64 n)
{
  sq_order=sq_order*10+n;
  return n+40;
}

U0 SethQueueRun()
{
  CTask *seth=cpu_structs[0].seth_task,*child;
  CJobCtrl *ctrl=&seth->srv_ctrl;
  CJob *a,*b;
  I64 mask=0,res,flags=GetRFlags;
  sq_order=0;
  PUSHFD
  CLI
  if (ctrl->next_waiting==ctrl)
    mask|=1;
  LBts(&seth->task_flags,TASKf_IDLE);
  LBts(&seth->task_flags,TASKf_AWAITING_MSG);
  a=JobQue(&SethValue,1,0,0);
  if (Bt(&seth->task_flags,TASKf_IDLE) &&
      !Bt(&seth->task_flags,TASKf_AWAITING_MSG))
    mask|=2;
  LBts(&seth->task_flags,TASKf_AWAITING_MSG);
  b=JobQue(&SethValue,2,0,0);
  if (Bt(&seth->task_flags,TASKf_IDLE) &&
      Bt(&seth->task_flags,TASKf_AWAITING_MSG))
    mask|=4;
  LBtr(&seth->task_flags,TASKf_AWAITING_MSG);
  if (a->ctrl==ctrl && b->ctrl==ctrl && ctrl->next_waiting==a &&
      a->next==b && b->last==a && ctrl->last_waiting==b)
    mask|=8;
  if (!(GetRFlags&0x200) && !Bt(&ctrl->flags,JOBCf_LOCKED) &&
      !JobResScan(a,&res) && !res)
    mask|=16;
  POPFD
  if (JobResGet(b)==42 && sq_order==12)
    mask|=32;
  child=SpawnQue(&TCChild,,"Seth child",0);
  if (child && child->parent_task==seth &&
      !StrCmp(child->task_name,"Seth child") && Kill(child))
    mask|=256;
  if (Bt(&a->flags,JOBf_DISPATCHED) && Bt(&a->flags,JOBf_DONE) &&
      JobResScan(a,&res) && res==41)
    mask|=64;
  if (!((GetRFlags^flags)&0x200) && !Bt(&Fs->task_flags,TASKf_IDLE))
    mask|=128;
  if (MEM_ADAM_STK==MEM_SETH_STK && MEM_SETH_STK==MEM_INTERRUPT_STK &&
      MEM_INTERRUPT_STK==MEM_DFT_STK && MEM_DFT_STK==0x40000 &&
      TASK_HASH_TABLE_SIZE==1024)
    mask|=512;
  "Seth queue %X DONE\n",mask;
}
