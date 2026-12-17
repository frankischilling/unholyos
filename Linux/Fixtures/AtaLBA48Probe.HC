#assert BDF_EXT_SIZE==1<<BDf_EXT_SIZE

U0 AtaLBA48Probe()
{
  CBlkDev *bd;
  CDrv *dv;
  I64 res=0,i,last=0x1000000FF,start=0xFFFFFFF,bytes=130*BLK_SIZE;
  U8 *buf=MAlloc(bytes),*pattern=MAlloc(bytes);
  if (Let2Drv('C',FALSE) || !buf || !pattern) goto done;
  bd=BlkDevNextFreeSlot('C',BDT_ATA);
  bd->base0=0x1F0;
  bd->base1=0x3F4;
  bd->unit=0;
  bd->drv_offset=3;
  if (BlkDevAdd(bd,7,TRUE,TRUE)!=1) goto done;
  dv=Let2Drv('C',FALSE);
  if (!dv || dv->bd!=bd || dv->size!=last-2 || bd->max_blk!=last ||
      !(bd->flags&BDF_EXT_SIZE) || !bd->dev_id_record ||
      !(bd->dev_id_record[86]&0x400)) goto done;
  res|=1;
  bd->flags&=~(BDF_INITIALIZED|BDF_EXT_SIZE);
  if (!BlkRead(dv,buf,last,1) || !(bd->flags&BDF_EXT_SIZE) ||
      buf[0]!=0x69 || buf[511]!=0x96) goto done;
  res|=2;
  for (i=0;i<bytes;i++) pattern[i]=i/BLK_SIZE+1;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (BlkWrite(dv,pattern,start,130)) {
    ATAReadBlks(bd,buf,start,130);
    if (!MemCmp(buf,pattern,bytes)) res|=4;
  }
  MemSet(pattern,0xA5,BLK_SIZE);
  ATAWriteBlks(bd,pattern,last,1);
  DskCacheInvalidate(dv);
  if (BlkRead(dv,buf,last,1) && !MemCmp(buf,pattern,BLK_SIZE)) res|=8;
  MemSet(pattern,0xFE,BLK_SIZE*2);
  try {
    ATAWriteBlks(bd,pattern,last,2);
  } catch {
    if (Fs->except_ch=='BlkDev') res|=16;
    Fs->catch_except=TRUE;
  }
  bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  bd->flags&=~BDF_EXT_SIZE;
  if (BlkDevAdd(bd,7,TRUE,TRUE)==1 && bd->flags&BDF_EXT_SIZE &&
      dv==Let2Drv('C') && dv->size==last-2 && bd->max_blk==last)
    res|=32;
done:
  Free(buf);
  Free(pattern);
  "ATA LBA48 %02X\n",res;
}
AtaLBA48Probe;
