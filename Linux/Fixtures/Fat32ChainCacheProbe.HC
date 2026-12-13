// ClusNumNext and DrvFATBlkSet in Terry A. Davis's Kernel/BlkDev.
// Only run on the test driver's disposable FAT32 snapshot.
I64 FatChainSwitchError(CDrv *dv,U8 *buf,I64 mode)
{
  I64 error=0;
  U0 (*set_cache)(CDrv *drive,I64 cluster,I64 selector);
  set_cache=&DrvFATBlkSet;
  try {
    if (!mode)
      ClusNumNext(dv,128);
    else if (mode==1)
      ClusBlkRead(dv,buf,128,1);
    else
      (*set_cache)(dv,128,3);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 Fat32ChainCacheProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 flags,res=0;
  U32 *a=MAlloc(BLK_SIZE),*buf=MAlloc(BLK_SIZE),*base;
  U0 (*set_cache)(CDrv *drive,I64 cluster,I64 selector);
  U0 (*clean_cache)(CDrv *drive,I64 selector);
  set_cache=&DrvFATBlkSet;
  clean_cache=&DrvFATBlkClean;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->fat1==dv->fat2 || dv->spc!=2 ||
      !a || !buf || !dv->cur_fat_blk || dv->fat_blk_dirty)
    goto done;
  bd=dv->bd;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  if (!BlkRead(dv,a,dv->fat1,1) || a[5]!=12 || a[12]!=7 || a[127] ||
      !BlkRead(dv,buf,dv->fat2,1) || MemCmp(a,buf,BLK_SIZE) ||
      !BlkRead(dv,buf,dv->fat1+1,1) || buf[0])
    goto restore;
  (*set_cache)(dv,5,3);
  base=dv->cur_fat_blk;
  // The raw word is compared to the end marker before the next lookup.
  base[5]=0x1000000C;
  if (ClusNumNext(dv,5)==-1) res|=1;
  // Leave a different link on the second copy, then select that sector.
  base[5]=7;
  dv->fat_blk_dirty|=1;
  (*clean_cache)(dv,1);
  (*set_cache)(dv,128,1);
  (*set_cache)(dv,5,1);
  if (base[5]==7 && ClusNumNext(dv,5)==7 && base[5]==7) res|=2;
  if (ClusBlkRead(dv,buf,5,1)==7 && base[5]==7) res|=4;
  if (res&4 && ClusBlkWrite(dv,buf,5,1)==7 && base[5]==7) res|=8;
  // Cross a sector boundary while a change to the previous one is pending.
  MemCpy(base,a,BLK_SIZE);
  base[127]=128;
  dv->fat_blk_dirty|=1;
  if (ClusNumNext(dv,128,0)==128 && !dv->cur_fat_blk_num &&
      dv->fat_blk_dirty&1) res|=16;
  bd->flags=(bd->flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (FatChainSwitchError(dv,buf,0)=='BlkDev' && !dv->owning_task &&
      !bd->owning_task && !dv->cur_fat_blk_num && dv->fat_blk_dirty&1)
    res|=256;
  if (DrvLock(dv)) {
    if (FatChainSwitchError(dv,buf,1)=='BlkDev' &&
        dv->owning_task==Fs && bd->owning_task==Fs) res|=512;
    DrvUnlock(dv);
  }
  if (FatChainSwitchError(dv,buf,2)=='BlkDev' && !dv->cur_fat_blk_num &&
      dv->fat_blk_dirty&1 && base[127]==128) res|=1024;
  bd->flags&=~BDF_READ_ONLY;
  if (ClusNumNext(dv,127,2)==-1 && dv->cur_fat_blk_num==1 &&
      !dv->fat_blk_dirty && base==dv->cur_fat_blk) res|=32;
  if (BlkRead(dv,buf,dv->fat1,1) && buf[127]==128 && buf[5]==12 &&
      BlkRead(dv,buf,dv->fat2,1) && buf[127]==128 && buf[5]==12) res|=64;
  (*set_cache)(dv,5,3);
  MemCpy(base,a,BLK_SIZE);
  dv->fat_blk_dirty|=1;
  (*clean_cache)(dv,3);
  if (BlkRead(dv,buf,dv->fat1,1) && !MemCmp(buf,a,BLK_SIZE) &&
      BlkRead(dv,buf,dv->fat2,1) && !MemCmp(buf,a,BLK_SIZE) &&
      !dv->owning_task && !bd->owning_task) res|=128;
restore:
  bd->flags=flags;
done:
  Free(buf);
  Free(a);
  "FAT32 chain cache %X DONE\n",res;
}

Fat32ChainCacheProbe;
