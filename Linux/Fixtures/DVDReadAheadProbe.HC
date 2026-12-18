// Terry A. Davis's DskATA.HC reads around each ATARBlks batch.
U0 DVDReadAheadProbe()
{
  CDrv *dv=Let2Drv('T');
  CBlkDev *bd=dv->bd;
  I64 old=bd->max_reads,flags=bd->flags,n,i,bits=0;
  I64 blk=dv->drv_offset+29,last=dv->drv_offset+dv->size-1;
  U8 *buf=MAlloc(19*BLK_SIZE),*cmp=MAlloc(19*BLK_SIZE);
  U0 (*drop)(CDrv *dv);
  U0 (*init)(I64 size);
  CCacheBlk *(*find)(CDrv *dv,I64 blk),*c;
  drop=&DskCacheInvalidate2;
  init=&DskCacheInit;
  find=&DskCacheFind;
  I64 size=0;
  Bool temporary=!blkdev.cache_base || blkdev.cache_size<64*BLK_SIZE;
  if (temporary && blkdev.cache_base) size=MSize(blkdev.cache_base);
  if (temporary) (*init)(0x10000);
  bd->max_reads=8;
  bd->flags|=BDF_READ_CACHE;
  (*drop)(dv);
  n=blkdev.read_cnt;
  if (BlkRead(dv,buf,blk,1) && blkdev.read_cnt==n+24) bits|=1;
  if (!(*find)(dv,blk-10) && (*find)(dv,blk-9) &&
        (*find)(dv,blk+14) && !(*find)(dv,blk+15)) bits|=2;
  if (blkdev.cache_ctrl->last_lru==(*find)(dv,blk)) bits|=4;
  n=blkdev.read_cnt;
  if (BlkRead(dv,cmp,blk-8,19) && blkdev.read_cnt==n &&
        !MemCmp(buf,cmp+8*BLK_SIZE,BLK_SIZE)) bits|=8;
  (*drop)(dv);
  n=blkdev.read_cnt;
  if (BlkRead(dv,buf,blk,19) && blkdev.read_cnt==n+72) bits|=16;
  for (i=0;i<19;i++) {
    c=(*find)(dv,blk+i);
    if (!c || MemCmp(c->body,buf+i*BLK_SIZE,BLK_SIZE)) break;
  }
  if (i==19) bits|=32;
  if ((*find)(dv,blk+30) && !(*find)(dv,blk+31)) bits|=64;
  bd->flags&=~BDF_READ_CACHE;
  (*drop)(dv);
  n=blkdev.read_cnt;
  if (BlkRead(dv,cmp,blk,19) && blkdev.read_cnt==n+72 &&
        !MemCmp(buf,cmp,19*BLK_SIZE) && !(*find)(dv,blk)) bits|=128;
  bd->flags|=BDF_READ_CACHE;
  n=blkdev.read_cnt;
  if (BlkRead(dv,buf,last,1) && blkdev.read_cnt==n+12) bits|=256;
  if (!(*find)(dv,last-12) && (*find)(dv,last-11) &&
        (*find)(dv,last) && !(*find)(dv,last+1)) bits|=512;
  (*drop)(dv);
  bd->max_reads=128;
  n=blkdev.read_cnt;
  if (BlkRead(dv,buf,dv->drv_offset,1) && blkdev.read_cnt==n+264 &&
        (*find)(dv,0) && (*find)(dv,263) && !(*find)(dv,264)) bits|=1024;
  bd->max_reads=old;
  bd->flags=flags;
  if (temporary) (*init)(size);
  Free(buf);
  Free(cmp);
  "DVD read ahead %X DONE\n",bits;
}
DVDReadAheadProbe;
