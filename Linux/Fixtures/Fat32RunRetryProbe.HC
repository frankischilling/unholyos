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

// DskClus.HC calls BlkRead once per cluster. Each call gives RCache
// another chance to consume the leading and trailing cached sectors.
I64 RunCacheReads(CFile *f,U8 *src,U8 *cached,U8 *out)
{
  CDrv *dv=f->dv;
  I64 mask,i,blk=Clus2Blk(dv,f->de.clus),last,passed=0,old_size=0;
  U8 *expected;
  U0 (*init)(I64 size_in_U8s);
  U0 (*add)(CDrv *drive,U8 *data,I64 block,I64 count);
  U0 (*invalidate)(CDrv *drive);
  init=&DskCacheInit;
  add=&DskCacheAdd;
  invalidate=&DskCacheInvalidate2;
  if (blkdev.cache_base) old_size=MSize(blkdev.cache_base);
  (*init)(0x2000);
  dv->bd->flags|=BDF_READ_CACHE;
  for (i=0;i<8;i++) MemSet(cached+i*BLK_SIZE,0x81+i,BLK_SIZE);
  ClusNumNext(dv,f->de.clus);
  for (mask=0;mask<256;mask++) {
    (*invalidate)(dv);
    last=7;
    for (i=0;i<8;i++)
      if (mask&(1<<i))
        (*add)(dv,cached+i*BLK_SIZE,blk+i,1);
      else
        last=i;
    f->clus=f->file_clus_num=-1;
    MemSet(out,0,8*BLK_SIZE);
    if (FBlkRead(f,out,0,8) && f->fblk_num==8 && f->file_clus_num==3 &&
        f->clus==f->de.clus+3 && !MemCmp(f->clus_buf,out+6*BLK_SIZE,2*BLK_SIZE) &&
        blkdev.cache_ctrl->last_lru->dv==dv && blkdev.cache_ctrl->last_lru->blk==blk+last) {
      for (i=0;i<8;i++) {
        expected=src;
        if (mask&(1<<i)) expected=cached;
        if (MemCmp(out+i*BLK_SIZE,expected+i*BLK_SIZE,BLK_SIZE)) break;
      }
      if (i==8) passed++;
    }
  }
  dv->bd->flags&=~BDF_READ_CACHE;
  (*init)(old_size);
  return passed;
}

U0 Fat32RunRetryProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  U8 *name="C:/SUB/Retry.BIN",*src=MAlloc(8*BLK_SIZE),*out=MAlloc(8*BLK_SIZE);
  U8 *next=MAlloc(8*BLK_SIZE);
  I64 flags,i,j,c,bits=0,reads=0;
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
    reads=RunCacheReads(f,src,next,out);
    f->clus=f->file_clus_num=-1;
    f->fblk_num=0;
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
  "FAT32 run retry %X %d DONE\n",bits,reads;
}
Fat32RunRetryProbe;
