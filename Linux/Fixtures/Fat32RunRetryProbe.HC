// Compare FSetClus and FBlkWrite in Terry A. Davis's Kernel/BlkDev/DskCFile.HC.
// The host gives each guest a disposable snapshot of the test disk.
I64 RunRetryRead(CFile *f,U8 *src,U8 *out,I64 index)
{
  CDrv *dv=f->dv;
  I64 saved=dv->size,c=f->de.clus+index,error=0,bits=0;
  MemSet(out,0xAA,8*BLK_SIZE);
  MemSet(f->clus_buf,0x55,2*BLK_SIZE);
  if (c<=U32_MAX)
    dv->size=Clus2Blk(dv,c)+1-dv->drv_offset;
  try {
    FBlkRead(f,out,0,8);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->size=saved;
  if (error=='Drv' && !f->fblk_num && f->clus==c &&
      f->file_clus_num==index && !dv->owning_task && !dv->bd->owning_task)
    bits|=1;
  if ((!index || !MemCmp(out,src,index*2*BLK_SIZE)) &&
      out[index*2*BLK_SIZE]==0xAA && out[8*BLK_SIZE-1]==0xAA)
    bits|=2;
  // A hit after the failed load returns the bytes left in the buffer.
  if (FBlkRead(f,out,index*2,2) && f->fblk_num==index*2+2 &&
      ((!index && out[0]==0x55 && out[2*BLK_SIZE-1]==0x55) ||
       (index && !MemCmp(out,src+(index-1)*2*BLK_SIZE,2*BLK_SIZE))))
    bits|=4;
  return bits;
}

I64 RunRetryWrite(CFile *f,U8 *src,U8 *old,U8 *out,I64 index)
{
  CDrv *dv=f->dv;
  I64 saved=dv->size,c=f->de.clus+index,error=0,bits=0;
  dv->size=Clus2Blk(dv,c)+1-dv->drv_offset;
  try {
    FBlkWrite(f,src,0,8);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->size=saved;
  if (error=='Drv' && !f->fblk_num && f->clus==c &&
      f->file_clus_num==index && !dv->owning_task && !dv->bd->owning_task)
    bits|=1;
  I64 n=index*2*BLK_SIZE;
  if (f->flags&FF_BUF_DIRTY && !MemCmp(f->clus_buf,src+n,2*BLK_SIZE) &&
      BlkRead(dv,out,Clus2Blk(dv,f->de.clus),8) &&
      (!n || !MemCmp(out,src,n)) && !MemCmp(out+n,old+n,8*BLK_SIZE-n))
    bits|=2;
  if (FBlkWrite(f,src,0,8) && f->fblk_num==8 &&
      f->file_clus_num==3 && f->flags&FF_BUF_DIRTY)
    bits|=4;
  return bits;
}

U0 Fat32RunRetryProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  U8 *name="C:/SUB/Retry.BIN",*src=MAlloc(8*BLK_SIZE),*out=MAlloc(8*BLK_SIZE);
  U8 *next=MAlloc(8*BLK_SIZE);
  I64 flags,i,j,c,bits=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->drv_offset!=2048 || dv->size!=132130 || FileFind(name)) goto done;
  bd=dv->bd;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  for (i=0;i<8;i++) MemSet(src+i*BLK_SIZE,0x31+i,BLK_SIZE);
  f=FOpen(name,"w",8);
  if (!f) goto restore;
  c=f->de.clus;
  if (ClusNumNext(dv,c,3)==c+3 && FBlkWrite(f,src,0,8)) bits|=1;
  FClose(f);
  if (!bits) goto remove;
  for (i=0;i<3;i++) {
    f=FOpen(name,"r");
    if (!f) goto remove;
    bits|=RunRetryRead(f,src,out,i)<<(1+i*6);
    FClose(f);
    f=FOpen(name,"w+");
    if (!f) goto remove;
    for (j=0;j<8;j++) MemSet(next+j*BLK_SIZE,0x41+i*8+j,BLK_SIZE);
    bits|=RunRetryWrite(f,next,src,out,i)<<(4+i*6);
    FClose(f);
    MemCpy(src,next,8*BLK_SIZE);
  }
  if (BlkRead(dv,out,Clus2Blk(dv,c),8) && !MemCmp(out,src,8*BLK_SIZE))
    bits|=1<<19;
  // The FAT link is a U32, but the directory entry retains all 64 bits.
  f=FOpen(name,"r");
  if (f) {
    ClusNumNext(dv,c);
    f->de.clus=c+0x100000000;
    bits|=RunRetryRead(f,src,out,0)<<20;
    f->de.clus=c;
    FClose(f);
  }
remove:
  Del(name,,,FALSE);
restore:
  bd->flags=flags;
done:
  Free(next);
  Free(out);
  Free(src);
  "FAT32 run retry %X DONE\n",bits;
}
Fat32RunRetryProbe;
