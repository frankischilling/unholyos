// Cache-only calls from Terry A. Davis's Kernel/BlkDev/DskCache.HC.
// None of the synthetic block numbers go to a device.
// The native mount path discards stale blocks before reusing a drive slot.
I64 DiskCacheDiscard(CDrv *dv,U8 *buf)
{
  U0 (*init)(I64 size);
  U0 (*add)(CDrv *drive,U8 *data,I64 block,I64 count);
  U0 (*invalidate)(CDrv *drive);
  CCacheBlk *(*find)(CDrv *drive,I64 block);
  CCacheBlk *base,*ctrl,*tail;
  CDrv *slot;
  I64 i,n,bits=0;
  init=&DskCacheInit;
  add=&DskCacheAdd;
  invalidate=&DskCacheInvalidate2;
  find=&DskCacheFind;
  if (Let2Drv('Q',FALSE)) return 0;
  slot=DrvMakeFreeSlot('Q');
  (*init)(0x2000);
  base=blkdev.cache_base;
  ctrl=blkdev.cache_ctrl;
  tail=ctrl->last_lru;
  (*add)(slot,buf,73,1);
  (*add)(dv,buf,73,1);
  (*add)(slot,buf,73+DSK_CACHE_HASH_SIZE,1);
  DrvMakeFreeSlot('Q');
  if (!(*find)(slot,73) && !(*find)(slot,73+DSK_CACHE_HASH_SIZE) &&
      (*find)(dv,73)==base+1 && ctrl->next_lru==base+3 &&
      ctrl->last_lru==base && base->last_lru==base+2 &&
      tail->next_lru==base+1) bits|=1;

  // Consume the entire prefix, then replace its first block.
  (*init)(0x2000);
  base=blkdev.cache_base;
  ctrl=blkdev.cache_ctrl;
  tail=ctrl->last_lru;
  n=blkdev.cache_size/BLK_SIZE;
  for (i=0;i<n-1;i++) (*add)(dv,buf,i,1);
  (*add)(slot,buf,n,1);
  (*add)(slot,buf,n+1,1);
  DrvMakeFreeSlot('Q');
  if (!(*find)(slot,n) && !(*find)(slot,n+1) &&
      (*find)(dv,1)==base+1 && ctrl->next_lru==base+1 &&
      ctrl->last_lru==tail && tail->last_lru==base) bits|=2;

  // A null key also selects every unused block and reverses their order.
  (*init)(0x2000);
  base=blkdev.cache_base;
  ctrl=blkdev.cache_ctrl;
  tail=ctrl->last_lru;
  (*add)(dv,buf,41,1);
  (*invalidate)(NULL);
  (*add)(slot,buf,42,1);
  (*add)(slot,buf,43,1);
  DrvMakeFreeSlot('Q');
  if (!(*find)(slot,42) && !(*find)(slot,43) &&
      ctrl->next_lru==tail-1 && ctrl->last_lru==base &&
      base->last_lru==tail) bits|=4;

  (*init)(0x2000);
  base=blkdev.cache_base;
  ctrl=blkdev.cache_ctrl;
  base[2].dv=dv;
  base[2].blk=19;
  (*invalidate)(dv);
  if (!base[2].dv && !base[2].blk && ctrl->last_lru==base+2) bits|=8;
  return bits;
}

U0 DiskCacheKeys()
{
  U0 (*init)(I64 size);
  U0 (*add)(CDrv *drive,U8 *data,I64 block,I64 count);
  U0 (*fetch)(CDrv *drive,U8 **data,I64 *block,I64 *count);
  U0 (*invalidate)(CDrv *drive);
  CDrv *dv=Let2Drv(':');
  CCacheBlk *tail;
  U8 *buf=MAlloc(3*BLK_SIZE),*out=MAlloc(4*BLK_SIZE),*p;
  I64 bits=0,size,c,n,i;
  init=&DskCacheInit;
  add=&DskCacheAdd;
  fetch=&RCache;
  invalidate=&DskCacheInvalidate2;

  // Start disabled so the failed allocation leaves no freed pointers.
  (*init)(0);
  size=blkdev.cache_size;
  try {
    (*init)(0x40000000); // The test machine has 512 MiB.
  } catch {
    if (Fs->except_ch=='OutMem') bits|=1;
    if (blkdev.cache_ctrl && !blkdev.cache_base && !blkdev.cache_hash_table &&
        blkdev.cache_size==size && !blkdev.cache_ctrl->next_lru &&
        !blkdev.cache_ctrl->last_lru) bits|=2;
    if (LBtr(&sys_semas[SEMA_DSK_CACHE],0)) bits|=4;
    Fs->catch_except=TRUE;
  }
  (*init)(0x4000);
  if (blkdev.cache_base && blkdev.cache_ctrl->next_lru==blkdev.cache_base &&
      !Bt(&sys_semas[SEMA_DSK_CACHE],0)) bits|=8;
  // A live reset frees three blocks before allocating the new ones.
  // The native failure path keeps the new controller for the retry.
  size=blkdev.cache_size;
  try {
    (*init)(0x40000000);
  } catch {
    if (Fs->except_ch=='OutMem' && blkdev.cache_ctrl && !blkdev.cache_base &&
        !blkdev.cache_hash_table && blkdev.cache_size==size &&
        !blkdev.cache_ctrl->next_lru && !blkdev.cache_ctrl->last_lru)
      bits|=0x1000;
    if (LBtr(&sys_semas[SEMA_DSK_CACHE],0)) bits|=0x2000;
    Fs->catch_except=TRUE;
  }
  (*init)(0x4000);
  if (blkdev.cache_base && blkdev.cache_hash_table && blkdev.cache_size==size &&
      blkdev.cache_ctrl->next_lru==blkdev.cache_base &&
      !Bt(&sys_semas[SEMA_DSK_CACHE],0)) bits|=0x4000;
  for (i=0;i<3;i++) MemSet(buf+i*BLK_SIZE,0x35+i,BLK_SIZE);
  (*add)(dv,buf,I64_MAX-1,3);
  tail=blkdev.cache_ctrl->last_lru;
  if (tail->blk==I64_MIN && tail->last_lru->blk==I64_MAX &&
      tail->last_lru->last_lru->blk==I64_MAX-1) bits|=16;
  c=I64_MAX-1; n=3; p=out;
  (*fetch)(dv,&p,&c,&n);
  if (!n && c==I64_MIN+1 && p==out+3*BLK_SIZE && !MemCmp(buf,out,3*BLK_SIZE))
    bits|=32;
  MemSet(out,0xCD,4*BLK_SIZE);
  c=I64_MAX-2; n=4; p=out;
  (*fetch)(dv,&p,&c,&n);
  if (n==1 && c==I64_MAX-2 && p==out && out[BLK_SIZE-1]==0xCD &&
      !MemCmp(buf,out+BLK_SIZE,3*BLK_SIZE)) bits|=64;

  (*add)(NULL,buf,42,1);
  c=42; n=1; p=out;
  (*fetch)(NULL,&p,&c,&n);
  if (!n && c==43 && p==out+BLK_SIZE && !MemCmp(buf,out,BLK_SIZE)) {
    (*invalidate)(NULL);
    c=42; n=1; p=out;
    (*fetch)(NULL,&p,&c,&n);
    if (n==1 && c==42 && p==out && blkdev.cache_ctrl->next_lru==tail->last_lru->last_lru)
      bits|=128;
  }
  bits|=DiskCacheDiscard(dv,buf)<<8;
  // Final probe in this VM. Drop the test cache before returning.
  (*init)(0);
  Free(out);
  Free(buf);
  "Cache keys %02X DONE\n",bits;
}

DiskCacheKeys;
