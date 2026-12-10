Bool AtaWriteRejected(CDrv *dv,U8 *buf,I64 blk,I64 cnt,I64 tag)
{
  try {
    BlkWrite(dv,buf,blk,cnt);
  } catch {
    Fs->catch_except=TRUE;
    return Fs->except_ch==tag;
  }
  return FALSE;
}

U0 AtaWriteRejectProbe()
{
  CDrv *dv=Let2Drv('C',FALSE),*dvd=Let2Drv(':',FALSE);
  U8 *buf=MAlloc(BLK_SIZE),*before=MAlloc(BLK_SIZE);
  I64 blk=dv->drv_offset+dv->size-132,i,res=0,flags=dv->bd->flags;
  if (BlkRead(dv,before,blk,1)) {
    dv->bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
    MemSet(buf,0xA5,BLK_SIZE);
    if (AtaWriteRejected(dv,buf,blk,1,'BlkDev') && BlkRead(dv,buf,blk,1)) {
      for (i=0;i<BLK_SIZE;i++) if (buf[i]!=before[i]) break;
      if (i==BLK_SIZE) res|=1;
    }
    dv->bd->flags|=BDF_READ_ONLY_OVERRIDE;
    if (AtaWriteRejected(dv,buf,dv->drv_offset-1,1,'Drv')) res|=2;
    if (AtaWriteRejected(dv,buf,dv->drv_offset+dv->size,1,'Drv')) res|=4;
    if (AtaWriteRejected(dv,buf,dv->drv_offset+dv->size-1,2,'Drv')) res|=8;
    dv->bd->flags=flags;
    if (AtaWriteRejected(dvd,buf,dvd->drv_offset,1,'BlkDev')) res|=16;
  }
  Free(buf);
  Free(before);
  "ATA reject probe %02X\n",res;
}
AtaWriteRejectProbe;
