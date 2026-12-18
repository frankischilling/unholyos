// Terry A. Davis's DskDrv.HC only invalidates an enabled read cache.
U0 CacheChangeProbe()
{
  I64 bits=0,flags,n;
  Bool temporary=!blkdev.cache_base;
  U0 (*drop)(CDrv *dv);
  U0 (*build)(CDrv *dv);
  U0 (*init)(I64 size);
  CCacheBlk *(*find)(CDrv *dv,I64 blk);
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*buf=MAlloc(BLK_SIZE);
  drop=&RedSeaFreeFreeLst;
  build=&RedSeaFreeLstBuild;
  init=&DskCacheInit;
  find=&DskCacheFind;
  if (Let2Drv('A',FALSE)) goto done;
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=511;
  BlkDevAdd(bd,,FALSE,TRUE);
  dv=Let2Drv('A');
  flags=bd->flags;
  if (temporary) (*init)(0x4000);
  bd->flags|=BDF_READ_CACHE;
  MemSet(buf,0x12,BLK_SIZE);
  BlkWrite(dv,buf,127,1);
  bd->RAM_dsk[127*BLK_SIZE]=0x34;
  if ((*find)(dv,127)) bits|=1;
  bd->flags&=~BDF_READ_CACHE;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  DskCacheInvalidate(dv);
  if (Fs->swap_cnter==n+2) bits|=1024;
  POPFD
  if ((*find)(dv,127)) bits|=2;
  if (BlkRead(dv,buf,127,1) && buf[0]==0x34) bits|=4;
  bd->flags|=BDF_REMOVABLE;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  DskChg('A');
  if (Fs->swap_cnter==n+4) bits|=2048;
  POPFD
  if (Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/") && (*find)(dv,127)) bits|=8;
  bd->flags|=BDF_READ_CACHE;
  if (BlkRead(dv,buf,127,1) && buf[0]==0x12) bits|=16;
  if (DrvLock(dv)) {
    PUSHFD
    CLI
    n=Fs->swap_cnter;
    DskChg('A');
    DskCacheInvalidate(dv);
    if (Fs->swap_cnter==n) bits|=4096;
    POPFD
    if (!(*find)(dv,127)) bits|=32;
    if (dv->owning_task==Fs && bd->owning_task==Fs) bits|=64;
    DrvUnlock(dv);
  }
  if (BlkRead(dv,buf,127,1) && buf[0]==0x34) bits|=128;
  bd->flags&=~BDF_REMOVABLE;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  DskChg('A');
  if (Fs->swap_cnter==n+2) bits|=8192;
  POPFD
  if ((*find)(dv,127)) bits|=256;
  DskCacheInvalidate(dv);
  if (!(*find)(dv,127) && !dv->owning_task && !bd->owning_task) bits|=512;
  BlkDevLock(bd);
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  DskCacheInvalidate(dv);
  if (Fs->swap_cnter==n+2 && !dv->owning_task && !bd->owning_task) bits|=16384;
  POPFD
  BlkDevUnlock(bd);
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  (*build)(dv);
  if (Fs->swap_cnter==n+2 && dv->next_free) bits|=32768;
  n=Fs->swap_cnter;
  (*drop)(dv);
  if (Fs->swap_cnter==n+2 && !dv->next_free) bits|=65536;
  POPFD
  Cd(saved);
  bd->flags=flags;
  if (temporary) (*init)(0);
  BlkDevDel(bd);
done:
  Free(buf);
  Free(saved);
  "Cache change %X DONE\n",bits;
}
CacheChangeProbe;
