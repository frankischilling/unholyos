// Repeat the whole-device faults through DskClus.HC on the owned image.
U0 AtaClusterProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U8 buf[BLK_SIZE];
  I64 flags,i,mask=0;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || dv->drv_offset!=3 ||
      dv->size!=11997 || bd->max_blk!=11999) return;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  // A whole drive has no formatted cluster size. Only block counts transfer.
  if (!dv->spc && ClusRead(dv,buf,4000,1)==4000) mask|=512;
  try {
    if (ClusBlkRead(dv,buf,4000,1)==4001) mask|=1;
  } catch {
    if (Fs->except_ch=='BlkDev') mask|=2;
    Fs->catch_except=TRUE;
  }
  if (!dv->owning_task && !bd->owning_task && DrvLock(dv)) {
    try {
      if (ClusBlkRead(dv,buf,4000,1)==4001) mask|=4;
    } catch {
      if (Fs->except_ch=='BlkDev') mask|=8;
      Fs->catch_except=TRUE;
    }
    if (dv->owning_task==Fs && bd->owning_task==Fs && DrvUnlock(dv)) mask|=16;
  }
  MemSet(buf,0x39,BLK_SIZE);
  try {
    if (!ClusBlkWrite(dv,buf,4001,1)) mask|=32;
  } catch {
    Fs->catch_except=TRUE;
  }
  if (ClusBlkRead(dv,buf,4001,1)==4002) {
    for (i=1;i<BLK_SIZE && buf[i]==buf[0];i++) {}
    if (i==BLK_SIZE && !buf[0]) mask|=64;
    if (i==BLK_SIZE && buf[0]==0x39) {
      MemSet(buf,0,BLK_SIZE);
      if (!ClusBlkWrite(dv,buf,4001,1)) mask|=128;
    }
  }
  if (!bd->owning_task && !dv->owning_task && ClusBlkRead(dv,buf,3,1)==4 &&
      buf[0]==0x42 && buf[511]==0x81) mask|=256;
  bd->flags=flags;
  "ATA cluster %X DONE\n",mask;
}

AtaClusterProbe;
