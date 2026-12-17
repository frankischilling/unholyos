// Check dirty sector handoff in Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC.
Bool PendingCopies(CDrv *dv,I64 c,I64 value)
{
  U32 buf[128];
  return BlkRead(dv,buf,dv->fat1+c/128,1) && buf[c%128]==value &&
         BlkRead(dv,buf,dv->fat2+c/128,1) && buf[c%128]==value;
}

U0 FatPendingProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 flags,bits=0,c;
  U32 *base;
  U8 info[512];
  U0 (*select)(CDrv *drive,I64 cluster,I64 copy);
  U0 (*clean)(CDrv *drive,I64 copy);
  U0 (*release)(CDrv *drive,I64 cluster);
  select=&DrvFATBlkSet;
  clean=&DrvFATBlkClean;
  release=&FAT32FreeClus;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || !dv->fis) goto done;
  bd=dv->bd;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  if (!PendingCopies(dv,16,0) || !PendingCopies(dv,384,0) ||
      !PendingCopies(dv,511,0)) goto restore;
  MemCpy(info,dv->fis,512);
  (*select)(dv,16,3);
  base=dv->cur_fat_blk;
  base[16]=0xA0000000;
  dv->fat_blk_dirty|=1;
  bd->flags=(bd->flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    (*clean)(dv,3);
  } catch {
    if (Fs->except_ch=='BlkDev' && dv->fat_blk_dirty && !dv->owning_task &&
        !bd->owning_task && PendingCopies(dv,16,0)) bits|=32;
    Fs->catch_except=TRUE;
  }
  try {
    (*clean)(dv,2);
    (*select)(dv,16,2);
    if (dv->fat_blk_dirty && base[16]==0xA0000000) bits|=64;
  } catch {
    Fs->catch_except=TRUE;
  }
  dv->fs_type=0;
  try {
    (*clean)(dv,3);
    if (dv->fat_blk_dirty) bits|=128;
  } catch {
    Fs->catch_except=TRUE;
  }
  dv->fs_type=FSt_FAT32;
  bd->flags&=~BDF_READ_ONLY;
  try {
    c=ClusAlloc(dv,0,257,TRUE);
    if (c==17 && !dv->fat_blk_dirty && PendingCopies(dv,16,0xA0000000))
      bits|=1;
    if (PendingCopies(dv,c,c+1) && PendingCopies(dv,127,128) &&
        PendingCopies(dv,255,256) && PendingCopies(dv,c+256,0x0FFFFFFF) &&
        !MemCmp(info,dv->fis,512)) bits|=2;
    (*select)(dv,384,3);
    base[0]=0x0FFFFFFF;
    dv->fat_blk_dirty|=1;
    (*release)(dv,c);
    if (!dv->fat_blk_dirty && PendingCopies(dv,384,0x0FFFFFFF) &&
        PendingCopies(dv,127,0) && PendingCopies(dv,255,0) &&
        PendingCopies(dv,c+256,0)) bits|=4;
    (*select)(dv,511,3);
    base[127]=0xB0000000;
    dv->fat_blk_dirty|=1;
    dv->fis->most_recently_alloced=510;
    c=ClusAlloc(dv,0,3);
    if (c==512 && PendingCopies(dv,511,0xB0000000) &&
        PendingCopies(dv,512,513) && PendingCopies(dv,514,0x0FFFFFFF) &&
        dv->fis->most_recently_alloced==514) bits|=8;
    (*release)(dv,c);
    if (PendingCopies(dv,512,0) && PendingCopies(dv,514,0) &&
        !dv->owning_task && !bd->owning_task) bits|=16;
  } catch {
    Fs->catch_except=TRUE;
  }
  (*select)(dv,16,3);
  base[16]=0;
  dv->fat_blk_dirty|=1;
  (*select)(dv,384,3);
  base[0]=base[127]=0;
  dv->fat_blk_dirty|=1;
  (*clean)(dv,3);
  MemCpy(dv->fis,info,512);
  BlkWrite(dv,info,dv->file_system_info_sect,1);
restore:
  bd->flags=flags;
done:
  "FAT pending %X DONE\n",bits;
}
FatPendingProbe;
