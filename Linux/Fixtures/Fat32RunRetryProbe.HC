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
I64 RunCacheReads(CFile *f,U8 *src,U8 *cached,U8 *out,Bool whole)
{
  CDrv *dv=f->dv;
  CCacheBlk *tail;
  I64 mask,i,blk=Clus2Blk(dv,f->de.clus),last,passed=0,size;
  I64 blocks=(f->de.size+BLK_SIZE-1)/BLK_SIZE;
  U8 *expected,*data;
  Bool okay;
  U0 (*add)(CDrv *drive,U8 *data,I64 block,I64 count);
  U0 (*invalidate)(CDrv *drive);
  add=&DskCacheAdd;
  invalidate=&DskCacheInvalidate2;
  for (i=0;i<8;i++) MemSet(cached+i*BLK_SIZE,0x81+i,BLK_SIZE);
  ClusNumNext(dv,f->de.clus);
  for (mask=0;mask<(1<<blocks);mask++) {
    (*invalidate)(dv);
    last=blk+blocks-1;
    // The first cluster loads FAT sector 1 after its two data blocks.
    if (whole) last=dv->fat1+1;
    for (i=0;i<blocks;i++) {
      if (mask&(1<<i))
        (*add)(dv,cached+i*BLK_SIZE,blk+i,1);
      else if (!whole || i>=dv->spc)
        last=blk+i;
    }
    if (whole) {
      data=FileRead(f->de.full_name,&size);
      okay=data && size==f->de.size && !data[size] && MSize(data)>=blocks*BLK_SIZE+1;
    } else {
      f->clus=f->file_clus_num=-1;
      data=out;
      MemSet(data,0,8*BLK_SIZE);
      okay=FBlkRead(f,data,0,8) && f->fblk_num==8 && f->file_clus_num==3 &&
           f->clus==f->de.clus+3 && !MemCmp(f->clus_buf,data+6*BLK_SIZE,2*BLK_SIZE);
    }
    tail=blkdev.cache_ctrl->last_lru;
    if (whole) {
      // DirContextDel returns to SUB. On the first iteration its FAT
      // sector is already cached by the lookup at the start of FileRead.
      if (dv->cur_fat_blk_num) okay=FALSE;
      if (mask) {
        if (tail->dv!=dv || tail->blk!=dv->fat1) okay=FALSE;
        tail=tail->last_lru;
      }
    }
    if (okay && tail->dv==dv && tail->blk==last) {
      for (i=0;i<blocks;i++) {
        expected=src;
        if (mask&(1<<i)) expected=cached;
        // Check the bytes after the terminator in the last sector too.
        if (whole && i==size/BLK_SIZE) data[size]=expected[size];
        if (MemCmp(data+i*BLK_SIZE,expected+i*BLK_SIZE,BLK_SIZE)) break;
      }
      if (i==blocks) passed++;
    }
    if (whole) Free(data);
  }
  return passed;
}

U0 Fat32RunRetryProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  CDirContext *dirc;
  U8 *name="C:/SUB/Retry.BIN",*src=MAlloc(8*BLK_SIZE),*out=MAlloc(8*BLK_SIZE);
  U8 *next=MAlloc(8*BLK_SIZE);
  I64 flags,i,j,c,bits=0,reads=0,whole=0,partial=0,old_size=0;
  U0 (*init)(I64 size_in_U8s);
  init=&DskCacheInit;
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
  // Keep the data links in FAT sector 1 and the directory in sector 0.
  if (!dv->fis) goto restore;
  dv->fis->most_recently_alloced=188;
  f=FOpen(name,"w",8);
  if (!f) goto restore;
  c=f->de.clus;
  if (c>=128 && c+3<256 && ClusNumNext(dv,c,3)==c+3 &&
      FBlkWrite(f,src,0,8)) bits|=1;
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
  f=FOpen(name,"r");
  if (f) {
    // Keep the working directory on the scratch drive between FileRead calls.
    dirc=DirContextNew(name);
    if (!dirc) {
      FClose(f);
      goto remove;
    }
    if (blkdev.cache_base) old_size=MSize(blkdev.cache_base);
    (*init)(0x8000);
    bd->flags|=BDF_READ_CACHE;
    reads=RunCacheReads(f,src,next,out,FALSE);
    whole=RunCacheReads(f,src,next,out,TRUE);
    bd->flags&=~BDF_READ_CACHE;
    // The FAT link is a U32, but the directory entry retains all 64 bits.
    f->clus=f->file_clus_num=-1;
    f->fblk_num=0;
    ClusNumNext(dv,c);
    f->de.clus=c+0x100000000;
    bits|=RunRetryRead(f,src,out,0)<<20;
    f->de.clus=c;
    FClose(f);
    f=FOpen(name,"w+");
    if (f) {
      f->de.size=6*BLK_SIZE+137;
      FClose(f);
      f=FOpen(name,"r");
      if (f) {
        bd->flags|=BDF_READ_CACHE;
        if (f->de.size==6*BLK_SIZE+137)
          partial=RunCacheReads(f,src,next,out,TRUE);
        bd->flags&=~BDF_READ_CACHE;
        FClose(f);
      }
    }
    (*init)(old_size);
    DirContextDel(dirc);
  }
remove:
  Del(name,,,FALSE);
restore:
  bd->flags=flags;
done:
  Free(next);
  Free(out);
  Free(src);
  "FAT32 run retry %X %d %d %d DONE\n",bits,reads,whole,partial;
}
Fat32RunRetryProbe;
