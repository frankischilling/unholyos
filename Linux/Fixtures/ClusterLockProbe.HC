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

Bool ClusterReadFramed(CDrv *dv,U8 *buf)
{
  I64 reg R12 value=11;
  U8 noreg byte=29;
  try {
    ClusBlkRead(dv,buf,dv->drv_offset+dv->size,1);
  } catch {
    Fs->catch_except=TRUE;
    return Fs->except_ch=='Drv' && value+byte==40;
  }
  return FALSE;
}

U0 ClusterLockProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 res=0;
  I64 reg R12 keep=17;
  U8 *buf=MAlloc(BLK_SIZE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  if (ClusterReadFails(dv,buf) && !dv->owning_task && !dv->bd->owning_task)
    res|=1;
  if (ClusterReadFramed(dv,buf) && keep==17)
    res|=4;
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
