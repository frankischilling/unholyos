// Exercise both walks in Terry A. Davis's FileSysFAT.HC::FAT32FreeClus.
I64 FatFreeOrderCase(CDrv *dv,I64 test)
{
  U32 a[512],b[512],disk[512];
  I64 bits=0;
  U0 (*select)(CDrv *drive,I64 cluster,I64 copy);
  U0 (*release)(CDrv *drive,I64 cluster);
  select=&DrvFATBlkSet;
  release=&FAT32FreeClus;
  MemSet(a,0,sizeof(a));
  MemSet(b,0,sizeof(b));
  (*select)(dv,2,3);
  if (!BlkRead(dv,disk,dv->fat1+10,4) || MemCmp(a,disk,sizeof(a)) ||
      !BlkRead(dv,disk,dv->fat2+10,4) || MemCmp(b,disk,sizeof(b)))
    return 0;
  if (!test) {
    // Separate middle links lead to the same final sector.
    a[0]=1408;
    b[0]=1536;
    a[128]=b[256]=1664;
    a[384]=b[384]=0x0FFFFFFF;
    b[128]=0x0FFFFFF8;
  } else if (test==1 || test==3) {
    // The full U32 in slot zero ends the walk.
    a[0]=b[0]=0xF0000501;
    if (test==3) a[0]=b[0]=0xF0000001;
    a[1]=b[1]=0x0FFFFFFF;
  } else {
    // Selecting the primary at the same sector retains the mirror bytes.
    a[0]=1281;
    b[0]=1282;
    a[1]=b[1]=a[2]=b[2]=0x0FFFFFFF;
  }
  if (!BlkWrite(dv,a,dv->fat1+10,4) || !BlkWrite(dv,b,dv->fat2+10,4))
    return 0;
  if (test==2) (*select)(dv,1280,1);
  (*release)(dv,1280);
  a[0]=b[0]=0;
  if (!test)
    a[128]=b[256]=a[384]=b[384]=0;
  else if (test==2)
    a[2]=b[2]=0;
  if (dv->cur_fat_blk_num==10+3*(!test) && !dv->fat_blk_dirty &&
      !dv->owning_task && !dv->bd->owning_task) bits|=1;
  if (BlkRead(dv,disk,dv->fat1+10,4) && !MemCmp(disk,a,sizeof(a))) bits|=2;
  if (BlkRead(dv,disk,dv->fat2+10,4) && !MemCmp(disk,b,sizeof(b))) bits|=4;
  (*select)(dv,2,3);
  MemSet(disk,0,sizeof(disk));
  if (BlkWrite(dv,disk,dv->fat1+10,4) && BlkWrite(dv,disk,dv->fat2+10,4))
    bits|=8;
  return bits;
}

U0 Fat32FreeOrderProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  I64 flags,i,bits=0;
  if (dv && dv->fs_type==FSt_FAT32 && dv->fat1!=dv->fat2 &&
      dv->drv_offset==2048 && dv->size==132130 && !dv->fat_blk_dirty) {
    flags=dv->bd->flags;
    dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
    for (i=0;i<4;i++)
      bits|=FatFreeOrderCase(dv,i)<<(4*i);
    dv->bd->flags=flags;
  }
  "FAT release order %X DONE\n",bits;
}
Fat32FreeOrderProbe;
