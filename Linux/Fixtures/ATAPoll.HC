// Exercise two unused IDE command ports in the VMware and QEMU test guests.
// DskATA.HC yields after three polls, even for an expired deadline.
class CATAPoll
{
  CBlkDev bd;
  Bool callback,returned,released,join;
};

U0 ATAPollEnd()
{
  CATAPoll *p=Fs->user_data;
  Bool (*nop)(CBlkDev *,F64);
  nop=&ATANop;
  p->released=!(*nop)(&p->bd,0.001);
  Exit;
}

U0 ATAPollWorker(CATAPoll *p)
{
  if (p->callback) {
    Fs->user_data=p;
    Fs->task_end_cb=&ATAPollEnd;
  }
  if (p->join)
    ATAPIStartStop(&p->bd,tS+0.25,TRUE);
  else
    ATAPIStartStop(&p->bd,tS+3.0,TRUE);
  p->returned=TRUE;
}

Bool ATAPollTasks(CATAPoll *p,Bool callback,Bool join)
{
  CTask *task;
  F64 limit=tS+2.0;
  Bool waiting,(*nop)(CBlkDev *,F64);
  nop=&ATANop;
  p->callback=callback;
  p->join=join;
  p->bd.last_time=0;
  p->returned=p->released=FALSE;
  task=Spawn(&ATAPollWorker,p);
  while (TaskValidate(task) && !p->bd.last_time && tS<limit)
    Yield;
  waiting=TaskValidate(task) && p->bd.last_time>0;
  if (join) {
    waiting=waiting && !(*nop)(&p->bd,0.001);
    DeathWait(&task);
    return waiting && p->returned;
  }
  if (waiting && !callback) {
    CBlkDev other;
    MemCpy(&other,&p->bd,sizeof(CBlkDev));
    other.base0=0x168;
    waiting=InU8(other.base0+ATAR0_STAT)==0xFF &&
            !(*nop)(&other,0.001) && !p->returned;
  }
  if (TaskValidate(task))
    Kill(task);
  DeathWait(&task);
  return waiting && !p->returned && p->released==callback && !(*nop)(&p->bd,0.001);
}

I64 ATAPollChecks()
{
  CATAPoll p;
  CBlkDev *bd=&p.bd;
  Bool (*idle)(CBlkDev *,F64),(*nop)(CBlkDev *,F64),(*ready)(CBlkDev *,F64),
       (*read)(CBlkDev *,F64,U8 *,I64,I64,Bool);
  U8 buf[DVD_BLK_SIZE],*stk=GetRSP;
  F64 limit=0.001;
  I64 bits=0,n,(*identify)(CBlkDev *,F64,Bool),(*maximum)(CBlkDev *,F64);
  MemSet(&p,0,sizeof(CATAPoll));
  bd->type=BDT_ATAPI;
  bd->base0=0x1E8;
  bd->blk_size=DVD_BLK_SIZE;
  idle=&ATAWaitNotBUSY;
  nop=&ATANop;
  ready=&ATAPIWaitReady;
  read=&ATAPIReadBlks2;
  identify=&ATAGetDevId;
  maximum=&ATAReadNativeMax;
  if (InU8(bd->base0+ATAR0_STAT)!=0xFF || tS<=limit)
    return 0;

  n=Fs->swap_cnter;
  if (!(*idle)(bd,limit) && Fs->swap_cnter>n) bits|=1;
  n=Fs->swap_cnter;
  if (!(*nop)(bd,limit) && Fs->swap_cnter>n) bits|=2;
  n=Fs->swap_cnter;
  if (!ATAPIStartStop(bd,limit,TRUE) && Fs->swap_cnter>n) bits|=4;
  n=Fs->swap_cnter;
  if (!(*ready)(bd,limit) && Fs->swap_cnter>n) bits|=8;
  n=Fs->swap_cnter;
  if (!(*read)(bd,limit,buf,0,1,FALSE) && Fs->swap_cnter>n) bits|=16;

  if (ATAPollTasks(&p,FALSE,FALSE)) bits|=32;
  if (ATAPollTasks(&p,TRUE,FALSE)) bits|=64;
  if (ATAPollTasks(&p,FALSE,TRUE)) bits|=2048;
  bd->type=BDT_ATA;
  bd->last_time=0;
  n=Fs->swap_cnter;
  if ((*identify)(bd,limit,TRUE)==BDT_NULL && Fs->swap_cnter>n &&
      bd->last_time>0 && !bd->dev_id_record) bits|=128;

  bd->last_time=0;
  bd->max_blk=456;
  n=Fs->swap_cnter;
  if (!(*maximum)(bd,limit) && Fs->swap_cnter>n &&
      !bd->last_time && bd->max_blk==456) bits|=256;
  bd->flags|=BDF_LAST_WAS_WRITE;
  n=Fs->swap_cnter;
  if (!(*maximum)(bd,limit) && Fs->swap_cnter>n &&
      !bd->last_time && bd->max_blk==456) bits|=512;
  if (GetRSP==stk) bits|=1024;
  return bits;
}

"ATA polling %X DONE\n",ATAPollChecks;
