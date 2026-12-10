U0 DiskBlockExceptionProbe()
{
  CDrv *dv=Let2Drv('B');
  CBlkDev *bd=dv->bd;
  I64 end_blk=dv->drv_offset+dv->size,flags=bd->flags;
  I64 noreg result=0;
  U8 *buf=MAlloc(2*BLK_SIZE);
  MemSet(buf,0xA5,2*BLK_SIZE);
  try {
    BlkRead(dv,buf,end_blk-1,2);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv' && *buf==0xA5 && !dv->owning_task && !bd->owning_task)
      result|=1;
  }
  try {
    BlkWrite(dv,buf,end_blk,1);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv' && !dv->owning_task && !bd->owning_task)
      result|=2;
  }
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    BlkWrite(dv,buf,end_blk-1,1);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='BlkDev' && !dv->owning_task && !bd->owning_task)
      result|=4;
  }
  bd->flags=flags;
  if (DrvLock(dv)) {
    try {
      BlkRead(dv,buf,end_blk,1);
    } catch {
      Fs->catch_except=TRUE;
      if (Fs->except_ch=='Drv' && dv->owning_task==Fs && bd->owning_task==Fs)
        result|=8;
    }
    DrvUnlock(dv);
  }
  if (BlkRead(dv,NULL,end_blk,0) && BlkWrite(dv,NULL,end_blk,0) &&
      BlkRead(dv,buf,end_blk-1,1) && !dv->owning_task && !bd->owning_task)
    result|=16;
  Free(buf);
  "Block exceptions %X DONE\n",result;
}

DiskBlockExceptionProbe;
