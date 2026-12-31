U0 DiskCacheRestore()
{
  U0 (*init)(I64);
  CDrv *dv=Let2Drv('T');
  I64 bits=0,n,blk=dv->drv_offset+29;
  U8 *a=MAlloc(BLK_SIZE),*b=MAlloc(BLK_SIZE);
  init=&DskCacheInit;
  if (!blkdev.cache_base && !blkdev.cache_ctrl && !blkdev.cache_hash_table)
    bits|=1;
  // Leave room for the test DVD when the two terminals and AutoComplete
  // enumerate the volume after the uncached reads.
  (*init)(0x800000);
  if (blkdev.cache_base && blkdev.cache_ctrl && blkdev.cache_hash_table)
    bits|=2;
  if (blkdev.cache_base &&
      blkdev.cache_size==MSize(blkdev.cache_base)/sizeof(CCacheBlk)*BLK_SIZE)
    bits|=4;
  if (!Bt(&sys_semas[SEMA_DSK_CACHE],0)) bits|=8;
  n=blkdev.read_cnt;
  if (BlkRead(dv,a,blk,1) && blkdev.read_cnt>n) bits|=16;
  n=blkdev.read_cnt;
  if (BlkRead(dv,b,blk,1) && blkdev.read_cnt==n && !MemCmp(a,b,BLK_SIZE))
    bits|=32;
  Free(b);
  Free(a);
  "Cache restored %X DONE\n",bits;
}
DiskCacheRestore;
