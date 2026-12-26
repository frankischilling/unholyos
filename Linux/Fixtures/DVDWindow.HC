// Terry A. Davis's Kernel/BlkDev/DskATA.HC splits requests in ATARBlks.
// ATAPIReadBlks can return more than max_reads from one optical read.
U0 DVDWindow()
{
  CDrv *dv=Let2Drv('T');
  CBlkDev *bd=dv->bd,*copy=MAlloc(sizeof(CBlkDev)),*p;
  U0 (*window)(CBlkDev *,U8 *,I64,I64);
  Bool (*raw)(CDrv *,U8 *,I64,I64);
  U0 (*drop)(CDrv *),(*init)(I64);
  CCacheBlk *(*find)(CDrv *,I64),*c;
  I64 n,i,k,limit=bd->max_reads,flags=bd->flags,bits=0,len,size=0;
  U8 *a=MAlloc(16*BLK_SIZE),*b=MAlloc(16*BLK_SIZE),*stk=GetRSP;
  Bool temporary=!blkdev.cache_base || blkdev.cache_size<32*BLK_SIZE;
  window=&ATAPIReadBlks;
  raw=&ATARBlks;
  drop=&DskCacheInvalidate2;
  init=&DskCacheInit;
  find=&DskCacheFind;
  if (temporary && blkdev.cache_base) size=MSize(blkdev.cache_base);
  if (temporary) (*init)(0x10000);
  if (BlkDevLock(bd)) {
    bd->flags&=~BDF_READ_CACHE;
    bd->max_reads=4;
    (*drop)(dv);
    (*raw)(dv,a,64,16);
    MemCpy(copy,bd,sizeof(CBlkDev));
    copy->lock_fwding=bd;
    copy->max_blk=0; // The volume bounds come from the first drive.
    for (k=0;k<2;k++) {
      p=bd;
      if (k) p=copy;
      for (i=0;i<4;i++) {
        len=9-i;
        MemSet(b,0x55,16*BLK_SIZE);
        n=blkdev.read_cnt;
        (*window)(p,b,64+i,len);
        if (blkdev.read_cnt==n+16 && !MemCmp(a+i*BLK_SIZE,b,len*BLK_SIZE) &&
              b[len*BLK_SIZE]==0x55)
          bits|=1<<(k*4+i);
      }
    }
    n=blkdev.read_cnt;
    if ((*raw)(dv,b,64,9) && blkdev.read_cnt==n+48 &&
          !MemCmp(a,b,9*BLK_SIZE)) bits|=256;
    if (!(*find)(dv,64)) bits|=512;

    // Use the copy's cache flag and the original drive as the cache key.
    copy->flags|=BDF_READ_CACHE;
    n=blkdev.read_cnt;
    (*window)(copy,b,64,12);
    if (blkdev.read_cnt==n+16 && !MemCmp(a,b,12*BLK_SIZE)) bits|=1024;
    for (i=0;i<12;i++) {
      c=(*find)(dv,64+i);
      if (!c || MemCmp(c->body,a+i*BLK_SIZE,BLK_SIZE)) break;
    }
    if (i==12 && !(*find)(dv,59) && (*find)(dv,60) &&
          !(*find)(dv,76) && blkdev.cache_ctrl->last_lru==(*find)(dv,75))
      bits|=2048;
    (*drop)(dv);

    bd->max_reads=0;
    n=blkdev.read_cnt;
    (*window)(bd,b,65,7);
    if (blkdev.read_cnt==n+8 && !MemCmp(a+BLK_SIZE,b,7*BLK_SIZE)) bits|=4096;
    n=blkdev.read_cnt;
    (*window)(bd,NULL,64,0);
    (*window)(copy,NULL,64,-1);
    if (blkdev.read_cnt==n) bits|=8192;
    bd->max_reads=limit;
    bd->flags=flags;
    if (!BlkDevLock(copy) && BlkDevUnlock(bd)) bits|=16384;
    // A fresh command through the copy should yield on release.
    copy->flags&=~BDF_READ_CACHE;
    copy->flags|=BDF_LAST_WAS_WRITE;
    copy->last_time=0;
    MemSet(b,0x55,16*BLK_SIZE);
    n=blkdev.read_cnt;
    PUSHFD
    CLI
    k=Fs->swap_cnter;
    (*window)(copy,b,64,12);
    if (Fs->swap_cnter>k) bits|=65536;
    POPFD
    if (BlkDevLock(copy) && BlkDevUnlock(copy)) bits|=131072;
    if (copy->last_time && !(copy->flags&BDF_LAST_WAS_WRITE)) bits|=262144;
    if (blkdev.read_cnt==n+16 && !MemCmp(a,b,12*BLK_SIZE) &&
          b[12*BLK_SIZE]==0x55) bits|=524288;
  }
  if (temporary) (*init)(size);
  Free(copy);
  Free(a);
  Free(b);
  if (GetRSP==stk) bits|=32768;
  "DVD window %X DONE\n",bits;
}
DVDWindow;
