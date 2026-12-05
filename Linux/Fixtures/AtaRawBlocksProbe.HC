U0 AtaRawBlocksProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U8 *saved,*buf,*pattern;
  I64 blk,bytes=2*BLK_SIZE,reads,writes,res=0,i,flags;
  Bool restore=FALSE;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || dv->size<150)
    return;
  blk=dv->drv_offset+dv->size-150;
  saved=MAlloc(bytes);
  buf=MAlloc(bytes);
  pattern=MAlloc(bytes);
  if (!saved || !buf || !pattern) goto done;
  for (i=0;i<bytes;i++) pattern[i]=i*17+3;
  flags=bd->flags;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  try {
    reads=blkdev.read_cnt;
    ATAReadBlks(bd,saved,blk,2);
    if (blkdev.read_cnt>=reads+2) res|=1;
    if (BlkRead(dv,buf,blk,2) && !MemCmp(buf,saved,bytes)) res|=2;
    writes=blkdev.write_cnt;
    restore=TRUE;
    ATAWriteBlks(bd,pattern,blk,2);
    if (blkdev.write_cnt==writes) res|=4;
    if (BlkRead(dv,buf,blk,2) && !MemCmp(buf,saved,bytes)) res|=8;
    MemSet(buf,0,bytes);
    ATAReadBlks(bd,buf,blk,2);
    if (!MemCmp(buf,pattern,bytes)) res|=16;
    DskCacheInvalidate(dv);
    if (BlkRead(dv,buf,blk,2) && !MemCmp(buf,pattern,bytes)) res|=128;
  } catch
    Fs->catch_except=TRUE;
  if (restore) {
    ATAWriteBlks(bd,saved,blk,2);
    DskCacheInvalidate(dv);
    if (BlkRead(dv,buf,blk,2) && !MemCmp(buf,saved,bytes)) res|=32;
  }
  try {
    ATAWriteBlks(bd,pattern,bd->max_blk,2);
  } catch {
    if (Fs->except_ch=='BlkDev') res|=64;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
done:
  Free(saved);
  Free(buf);
  Free(pattern);
  "ATA raw blocks %02X\n",res;
}
AtaRawBlocksProbe;
