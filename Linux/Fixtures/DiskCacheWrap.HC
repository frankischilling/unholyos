// Cross the last hash bucket in Terry A. Davis's Kernel/BlkDev/DskCache.HC.
U0 DiskCacheWrap()
{
  I64 blk=DSK_CACHE_HASH_SIZE-1,i,c,n,res=0;
  Bool enabled=ToBool(blkdev.cache_base);
  CBlkDev *bd;
  CDrv *dv,*dvd=Let2Drv(':');
  CCacheBlk *newest;
  U8 *buf=MAlloc(5*BLK_SIZE),*out=MAlloc(5*BLK_SIZE),*p;
  U0 (*init)(I64 size);
  U0 (*invalidate)(CDrv *drive);
  U0 (*add)(CDrv *drive,U8 *data,I64 block,I64 count);
  U0 (*fetch)(CDrv *drive,U8 **data,I64 *block,I64 *count);
  init=&DskCacheInit;
  invalidate=&DskCacheInvalidate2;
  add=&DskCacheAdd;
  fetch=&RCache;
  if (!buf || !out || !dvd || Let2Drv('A',FALSE)) goto done;
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  if (!bd) goto done;
  bd->max_blk=blk+64;
  BlkDevAdd(bd,,FALSE,TRUE);
  dv=Let2Drv('A',FALSE);
  if (!dv || dv->bd!=bd) goto release;
  if (!enabled) (*init)(0x4000);
  bd->flags|=BDF_READ_CACHE;
  for (i=0;i<5;i++) MemSet(buf+BLK_SIZE*i,0x50+i,BLK_SIZE);
  if (BlkWrite(dv,buf,blk-1,5)) res|=1;
  (*add)(dvd,buf,blk,1);
  (*add)(dv,buf+4*BLK_SIZE,blk+DSK_CACHE_HASH_SIZE,1);
  for (i=1;i<=3;i++) MemSet(buf+BLK_SIZE*i,0xA0+i,BLK_SIZE);
  if (BlkWrite(dv,buf+BLK_SIZE,blk,3)) res|=2;
  newest=blkdev.cache_ctrl->last_lru;
  c=blk-1; n=5; p=out;
  (*fetch)(dv,&p,&c,&n);
  if (!n && c==blk+4 && p==out+5*BLK_SIZE && !MemCmp(buf,out,5*BLK_SIZE))
    res|=4;
  c=blk; n=1; p=out;
  (*fetch)(dvd,&p,&c,&n);
  if (!n && !MemCmp(buf,out,BLK_SIZE)) res|=8;
  c=blk+DSK_CACHE_HASH_SIZE; n=1; p=out;
  (*fetch)(dv,&p,&c,&n);
  if (!n && !MemCmp(buf+4*BLK_SIZE,out,BLK_SIZE)) res|=16;
  if (newest==blkdev.cache_ctrl->last_lru && newest->dv==dv &&
      newest->blk==blk+2 && newest->last_lru->blk==blk+1 &&
      newest->last_lru->last_lru->blk==blk) res|=32;
  (*invalidate)(dvd);
  (*invalidate)(dv);
  if (!enabled) (*init)(0);
release:
  BlkDevDel(bd);
done:
  Free(buf);
  Free(out);
  "Cache wrap %02X\n",res;
}

DiskCacheWrap;
