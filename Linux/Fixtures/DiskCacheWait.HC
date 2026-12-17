// Exercise Terry A. Davis's Kernel/BlkDev/DskCache.HC and Kernel/EdLite.HC.
I64 dcw_state,dcw_swaps,dcw_cpu;
U8 dcw_buf[BLK_SIZE];

U0 DCWWorker(CDrv *dv)
{
  U0 (*add)(CDrv *drive,U8 *buf,I64 blk,I64 cnt);
  add=&DskCacheAdd;
  dcw_cpu=Gs->num;
  dcw_state=1;
  while (dcw_state==1) Yield;
  if (dcw_state!=2) return;
  PUSHFD
  CLI
  dcw_swaps=Fs->swap_cnter;
  dcw_state=3;
  if (dv)
    (*add)(dv,dcw_buf,0x40000000,1);
  else
    FixSet("B:/CacheWait.HC",37);
  dcw_swaps=Fs->swap_cnter-dcw_swaps;
  POPFD
  dcw_state=4;
}

Bool DCWContend(CDrv *dv,I64 cpu)
{
  CTask *task;
  I64 i,sema=SEMA_DSK_CACHE;
  Bool waiting;
  if (!dv) sema=SEMA_FIX;
  dcw_state=0;
  task=Spawn(&DCWWorker,dv,"Semaphore waiter",cpu,Fs);
  if (!task) return FALSE;
  for (i=0;!dcw_state && i<500;i++) Sleep(1);
  while (LBts(&sys_semas[sema],0)) Yield;
  dcw_state=2;
  // Stay runnable while the other task yields with interrupts masked.
  for (i=0;dcw_state==2 && i<50000;i++) Yield;
  for (i=0;dcw_state==3 && task->swap_cnter==dcw_swaps && i<50000;i++)
    Yield;
  waiting=dcw_state==3 && task->swap_cnter!=dcw_swaps;
  LBtr(&sys_semas[sema],0);
  for (i=0;TaskValidate(task) && i<500;i++) Sleep(1);
  return waiting && dcw_state==4 && dcw_cpu==cpu && dcw_swaps>0 &&
         !TaskValidate(task);
}

U0 DiskCacheWait()
{
  I64 bits=0,blk=0x40000000,n=1,i;
  U8 *p=dcw_buf;
  CDrv *dv=Let2Drv(':');
  CCacheBlk *head,*a,*b,*c,*base;
  U0 (*init)(I64 size);
  U0 (*add)(CDrv *drive,U8 *buf,I64 block,I64 cnt);
  U0 (*fetch)(CDrv *drive,U8 **buf,I64 *block,I64 *cnt);
  U0 (*invalidate)(CDrv *drive);
  I64 (*hash)(I64 block);
  CCacheBlk *(*find)(CDrv *drive,I64 block);
  U0 (*rem)(CCacheBlk *entry);
  U0 (*ins)(CCacheBlk *entry);
  init=&DskCacheInit;
  add=&DskCacheAdd;
  fetch=&RCache;
  invalidate=&DskCacheInvalidate2;
  hash=&DskCacheHash;
  find=&DskCacheFind;
  rem=&DskCacheQueRem;
  ins=&DskCacheQueIns;
  while (LBts(&sys_semas[SEMA_DSK_CACHE],0)) Yield;
  PUSHFD
  CLI
  // Hide the cache for these three calls without reallocating the boot cache.
  base=blkdev.cache_base;
  blkdev.cache_base=NULL;
  i=Fs->swap_cnter;
  (*add)(dv,p,blk,n);
  (*fetch)(dv,&p,&blk,&n);
  (*invalidate)(dv);
  if (i==Fs->swap_cnter && p==dcw_buf && blk==0x40000000 && n==1 &&
      Bt(&sys_semas[SEMA_DSK_CACHE],0)) bits|=1;
  blkdev.cache_base=base;
  LBtr(&sys_semas[SEMA_DSK_CACHE],0);
  POPFD
  if (!base) (*init)(0x4000);
  MemSet(dcw_buf,0x33,BLK_SIZE);
  (*add)(dv,p,blk+2*DSK_CACHE_HASH_SIZE,1);
  MemSet(dcw_buf,0xA5,BLK_SIZE);
  if (DCWContend(dv,Gs->num)) bits|=2;
  if (DCWContend(dv,(Gs->num+1)%mp_cnt)) bits|=4;
  MemSet(dcw_buf,0x5A,BLK_SIZE);
  (*add)(dv,p,blk+DSK_CACHE_HASH_SIZE,1);
  while (LBts(&sys_semas[SEMA_DSK_CACHE],0)) Yield;
  head=(*hash)(blk);
  a=(*find)(dv,blk);
  b=(*find)(dv,blk+DSK_CACHE_HASH_SIZE);
  c=(*find)(dv,blk+2*DSK_CACHE_HASH_SIZE);
  if (a && b && c && head==(*hash)(blk+DSK_CACHE_HASH_SIZE) &&
      head->next_hash==b && b->next_hash==a && a->last_hash==b &&
      a->next_hash==c && c->last_hash==a && c->body[0]==0x33 &&
      a->body[0]==0xA5 && b->body[0]==0x5A) {
    bits|=8;
    (*rem)(a);
    if (!(*find)(dv,blk) && c->last_hash==b && b->next_hash==c &&
        b->last_lru!=a) bits|=16;
    (*ins)(a);
    if ((*find)(dv,blk)==a && head->next_hash==a && a->next_hash==b &&
        b->last_hash==a && b->next_hash==c && c->last_hash==b &&
        blkdev.cache_ctrl->last_lru==a &&
        a->last_lru==b && b->next_lru==a) bits|=32;
  }
  LBtr(&sys_semas[SEMA_DSK_CACHE],0);
  (*invalidate)(dv);
  if (!base) (*init)(0);
  if (DCWContend(NULL,Gs->num) && dbg.fix_file_line &&
      !StrCmp(dbg.fix_file_line,"FL:B:/CacheWait.HC,37")) bits|=64;
  "Cache wait %X DONE\n",bits;
}

DiskCacheWait;
