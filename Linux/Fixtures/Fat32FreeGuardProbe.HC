// UnholyOS checks both chains before changing a mounted filesystem.
U0 Fat32FreeGuardProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  U32 a[128],b[128],disk[128],saved[128];
  U0 (*release)(CDrv *drive,I64 cluster);
  I64 flags,i,error,bits=0;
  release=&FAT32FreeClus;
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->fat1==dv->fat2 ||
      dv->drv_offset!=2048 || dv->size!=132130 || dv->fat_blk_dirty) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  if (!BlkRead(dv,saved,dv->fat1+10,1) || saved[0] ||
      !BlkRead(dv,disk,dv->fat2+10,1) || MemCmp(disk,saved,512))
    goto restore;
  MemCpy(a,saved,512);
  MemCpy(b,saved,512);
  a[0]=0x0FFFFFFF;
  if (!BlkWrite(dv,a,dv->fat1+10,1)) goto restore;
  for (i=0;i<3;i++) {
    if (!i) b[0]=1280;
    if (i==1) b[0]=dv->root_clus;
    if (i==2) b[0]=0x0FFFFFF7;
    if (!BlkWrite(dv,b,dv->fat2+10,1)) break;
    error=0;
    try {
      (*release)(dv,1280);
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error=='Drv' && !dv->owning_task && !dv->bd->owning_task &&
        !dv->fat_blk_dirty && BlkRead(dv,disk,dv->fat1+10,1) &&
        !MemCmp(disk,a,512) && BlkRead(dv,disk,dv->fat2+10,1) &&
        !MemCmp(disk,b,512)) bits|=1<<i;
  }
  if (BlkWrite(dv,saved,dv->fat1+10,1) && BlkWrite(dv,saved,dv->fat2+10,1))
    bits|=8;
restore:
  dv->bd->flags=flags;
done:
  "FAT release guard %X DONE\n",bits;
}
Fat32FreeGuardProbe;
