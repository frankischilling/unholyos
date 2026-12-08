Bool ClusterReadFails(CDrv *dv,U8 *buf)
{
  try {
    ClusBlkRead(dv,buf,dv->drv_offset+dv->size,1);
  } catch {
    Fs->catch_except=TRUE;
    return Fs->except_ch=='Drv';
  }
  return FALSE;
}

U0 ClusterLockProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 res=0;
  U8 *buf=MAlloc(BLK_SIZE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  if (ClusterReadFails(dv,buf) && !dv->owning_task && !dv->bd->owning_task)
    res|=1;
  if (DrvLock(dv)) {
    if (ClusNumNext(dv,dv->data_area)==dv->data_area+1 &&
        ClusterReadFails(dv,buf) && dv->owning_task==Fs && dv->bd->owning_task==Fs)
      res|=2;
    DrvUnlock(dv);
  }
  Free(buf);
  "Cluster lock %X\n",res;
}
ClusterLockProbe;
