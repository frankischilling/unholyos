I64 FatProtectedWrite(CDrv *dv,U8 *buf,I64 c,I64 count,Bool whole=FALSE)
{
  I64 error=0;
  try {
    if (whole)
      ClusWrite(dv,buf,c,count);
    else
      ClusBlkWrite(dv,buf,c,count);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 Fat32ClusterProtectProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 bits=0,flags,bad;
  U8 *original=MAlloc(4*BLK_SIZE),*buf=MAlloc(4*BLK_SIZE),
      *out=MAlloc(4*BLK_SIZE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      ClusNumNext(dv,5)!=12 || ClusNumNext(dv,12)!=7 ||
      ClusRead(dv,original,5,2)!=7)
    goto done;
  bits|=1;
  bd=dv->bd;
  flags=bd->flags;
  bad=(dv->drv_offset+dv->size-dv->data_area+dv->spc-1)/dv->spc;
  MemSet(buf,0xA7,4*BLK_SIZE);
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (FatProtectedWrite(dv,buf,5,3)=='BlkDev' &&
      !dv->owning_task && !bd->owning_task)
    bits|=2;
  if (FatProtectedWrite(dv,buf,bad,1)=='BlkDev' &&
      !dv->owning_task && !bd->owning_task)
    bits|=4;
  if (DrvLock(dv)) {
    if (FatProtectedWrite(dv,buf,5,1,TRUE)=='BlkDev' &&
        dv->owning_task==Fs && bd->owning_task==Fs)
      bits|=8;
    DrvUnlock(dv);
  }
  if (ClusBlkWrite(dv,buf,5,0)==5 &&
      ClusRead(dv,out,5,2)==7 && !MemCmp(out,original,4*BLK_SIZE))
    bits|=16;
  if (FatProtectedWrite(dv,buf,-1,1)=='Drv' &&
      !dv->owning_task && !bd->owning_task)
    bits|=32;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (ClusBlkWrite(dv,buf,5,3)==7 && ClusRead(dv,out,5,2)==7 &&
      !MemCmp(out,buf,3*BLK_SIZE) &&
      !MemCmp(out+3*BLK_SIZE,original+3*BLK_SIZE,BLK_SIZE))
    bits|=64;
  if (ClusBlkWrite(dv,original,5,3)==7 &&
      ClusRead(dv,out,5,2)==7 && !MemCmp(out,original,4*BLK_SIZE))
    bits|=128;
  bd->flags=flags;
done:
  Free(out);
  Free(buf);
  Free(original);
  "FAT32 cluster protection %02X DONE\n",bits;
}
Fat32ClusterProtectProbe;
