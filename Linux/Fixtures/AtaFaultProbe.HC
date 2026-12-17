// The whole-device test owns this disk and injects one persistent error.
// Check the guest exception, lock release and the next transfer separately.
U0 AtaFaultProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile f;
  U8 *buf;
  I64 flags,i,mask=0,expected=0,state=0;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || dv->drv_offset!=3 ||
      dv->size!=11997 || bd->max_blk!=11999) return;
  buf=CAlloc(BLK_SIZE);
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  bd->flags|=BDF_LAST_WAS_WRITE;
  bd->last_time=0;
  MemSet(buf,0xAC,BLK_SIZE);
  try {
    if (BlkRead(dv,buf,4000,1)) mask|=1;
  } catch {
    if (Fs->except_ch=='BlkDev') mask|=2;
    Fs->catch_except=TRUE;
  }
  if (0<bd->last_time<=tS) state|=1;
  if (!(bd->flags&BDF_LAST_WAS_WRITE)) state|=2;
  for (i=0;i<BLK_SIZE && !buf[i];i++) {}
  if (i==BLK_SIZE) state|=4;
  if (!dv->owning_task && !bd->owning_task &&
      !(dv->locked_flags & (1<<DVlf_LOCKED)) &&
      !(bd->locked_flags & (1<<BDlf_LOCKED))) mask|=4;
  MemSet(&f,0,sizeof(CFile));
  f.dv=dv;
  f.flags=FF_CONTIGUOUS;
  f.de.clus=3999;
  f.de.size=2*BLK_SIZE;
  f.max_blk=f.fblk_num=1;
  if (DrvLock(dv)) {
    try {
      if (FBlkRead(&f,buf) && f.fblk_num==2) mask|=256;
    } catch {
      if (Fs->except_ch=='BlkDev' && f.fblk_num==1) mask|=512;
      Fs->catch_except=TRUE;
    }
    if (dv->owning_task==Fs && bd->owning_task==Fs && DrvUnlock(dv)) mask|=1024;
  }
  MemSet(buf,0x52,BLK_SIZE);
  try {
    if (BlkWrite(dv,buf,4001,1)) mask|=8;
  } catch {
    if (Fs->except_ch=='BlkDev') mask|=16;
    Fs->catch_except=TRUE;
  }
  if (!dv->owning_task && !bd->owning_task &&
      !(dv->locked_flags & (1<<DVlf_LOCKED)) &&
      !(bd->locked_flags & (1<<BDlf_LOCKED))) mask|=32;
  if (BlkRead(dv,buf,3,1) && buf[0]==0x42 && buf[511]==0x81) mask|=64;
  if (BlkRead(dv,buf,4001,1)) {
    if (mask&8) expected=0x52;
    for (i=0;i<BLK_SIZE && buf[i]==expected;i++) {}
    if (i==BLK_SIZE) mask|=128;
  }
  if (mask&128 && mask&8) {
    MemSet(buf,0,BLK_SIZE);
    BlkWrite(dv,buf,4001,1);
  }
  bd->last_time=0;
  ATAReadBlks(bd,buf,4002,1);
  if (0<bd->last_time<=tS && !(bd->flags&BDF_LAST_WAS_WRITE)) state|=8;
  bd->last_time=0;
  ATAWriteBlks(bd,buf,4002,1);
  if (0<bd->last_time<=tS && bd->flags&BDF_LAST_WAS_WRITE) state|=16;
  bd->flags=flags;
  Free(buf);
  "ATA faults %03X state %X DONE\n",mask,state;
}

AtaFaultProbe;
