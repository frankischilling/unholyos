I64 ClusterProtectedWrite(CDrv *dv,U8 *buf,I64 c,Bool whole)
{
  I64 error=0;
  try {
    if (whole)
      ClusWrite(dv,buf,c,1);
    else
      ClusBlkWrite(dv,buf,c,1);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 ClusterProtectProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 bits=0,c,flags;
  U8 *buf=MAlloc(BLK_SIZE),*out=MAlloc(BLK_SIZE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  bd=dv->bd;
  flags=bd->flags;
  c=ClusAlloc(dv,,1,TRUE);
  MemSet(buf,0x39,BLK_SIZE);
  ClusBlkWrite(dv,buf,c,1);
  MemSet(buf,0x7A,BLK_SIZE);
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (ClusterProtectedWrite(dv,buf,c,FALSE)=='BlkDev' &&
      !dv->owning_task && !bd->owning_task)
    bits|=1;
  if (ClusterProtectedWrite(dv,buf,dv->drv_offset+dv->size,FALSE)=='BlkDev' &&
      !dv->owning_task && !bd->owning_task)
    bits|=2;
  if (DrvLock(dv)) {
    if (ClusterProtectedWrite(dv,buf,c,TRUE)=='BlkDev' &&
        dv->owning_task==Fs && bd->owning_task==Fs)
      bits|=4;
    DrvUnlock(dv);
  }
  if (ClusBlkWrite(dv,buf,c,0)==c &&
      ClusBlkRead(dv,out,c,1)==c+1 && out[0]==0x39 &&
      out[BLK_SIZE-1]==0x39)
    bits|=8;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (!ClusBlkWrite(dv,buf,c,1) &&
      ClusBlkRead(dv,out,c,1)==c+1 && !MemCmp(buf,out,BLK_SIZE))
    bits|=16;
  bd->flags=flags;
  if (ClusterProtectedWrite(dv,buf,dv->drv_offset+dv->size,FALSE)=='Drv' &&
      !dv->owning_task && !bd->owning_task)
    bits|=32;
  RedSeaFreeClus(dv,c,1);
  Free(out);
  Free(buf);
  "Cluster protection %02X DONE\n",bits;
}
ClusterProtectProbe;
