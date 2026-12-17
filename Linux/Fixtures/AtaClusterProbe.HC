// Use a private RedSea bitmap view over the two fault sectors.
I64 AtaBitmapFault(CDrv *drive)
{
  CDrv local,*dv=&local;
  I64 bits=0;
  U0 (*alloc)(CDrv *drive);
  U0 (*select)(CDrv *drive,I64 cluster,I64 copy);
  U0 (*clean)(CDrv *drive,I64 copy);
  alloc=&DrvFATBlkAlloc;
  select=&DrvFATBlkSet;
  clean=&DrvFATBlkClean;
  MemCpy(dv,drive,sizeof(CDrv));
  dv->cur_fat_blk=NULL;
  dv->fat1=dv->fat2=3999;
  dv->data_area=4001;
  (*alloc)(dv);
  MemSet(dv->cur_fat_blk,0xA5,BLK_SIZE);
  if (DrvLock(dv)) {
    try {
      (*select)(dv,4001+4096,3);
      bits|=1;
    } catch {
      if (Fs->except_ch=='BlkDev') bits|=2;
      Fs->catch_except=TRUE;
    }
    if (dv->owning_task==Fs && dv->bd->owning_task==Fs && DrvUnlock(dv))
      bits|=4;
  }
  if (dv->cur_fat_blk_num==1 && !dv->cur_fat_blk[0] &&
      !dv->cur_fat_blk[127]) bits|=8;
  try {
    (*select)(dv,4001+4096,3);
    (*select)(dv,4001+8192,3);
    if (dv->cur_fat_blk_num==2) {
      bits|=16;
      dv->fat_blk_dirty|=1;
      (*clean)(dv,2);
      if (!dv->fat_blk_dirty && !dv->owning_task && !dv->bd->owning_task)
        bits|=32;
    }
  } catch {
    Fs->catch_except=TRUE;
  }
  dv->fat1=dv->fat2=4000;
  dv->fat_blk_dirty=1;
  try {
    (*alloc)(dv);
    bits|=64;
  } catch {
    if (Fs->except_ch=='BlkDev') bits|=128;
    Fs->catch_except=TRUE;
  }
  if (!dv->cur_fat_blk_num && !dv->fat_blk_dirty && dv->cur_fat_blk &&
      !dv->cur_fat_blk[0] && !dv->cur_fat_blk[127] &&
      !dv->owning_task && !dv->bd->owning_task) bits|=256;
  Free(dv->cur_fat_blk);
  return bits;
}

// Repeat the whole-device faults through DskClus.HC on the owned image.
U0 AtaClusterProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U8 buf[BLK_SIZE];
  I64 flags,i,mask=0;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || dv->drv_offset!=3 ||
      dv->size!=11997 || bd->max_blk!=11999) return;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  // A whole drive has no formatted cluster size. Only block counts transfer.
  if (!dv->spc && ClusRead(dv,buf,4000,1)==4000) mask|=512;
  try {
    if (ClusBlkRead(dv,buf,4000,1)==4001) mask|=1;
  } catch {
    if (Fs->except_ch=='BlkDev') mask|=2;
    Fs->catch_except=TRUE;
  }
  if (!dv->owning_task && !bd->owning_task && DrvLock(dv)) {
    try {
      if (ClusBlkRead(dv,buf,4000,1)==4001) mask|=4;
    } catch {
      if (Fs->except_ch=='BlkDev') mask|=8;
      Fs->catch_except=TRUE;
    }
    if (dv->owning_task==Fs && bd->owning_task==Fs && DrvUnlock(dv)) mask|=16;
  }
  MemSet(buf,0x39,BLK_SIZE);
  try {
    if (!ClusBlkWrite(dv,buf,4001,1)) mask|=32;
  } catch {
    Fs->catch_except=TRUE;
  }
  if (ClusBlkRead(dv,buf,4001,1)==4002) {
    for (i=1;i<BLK_SIZE && buf[i]==buf[0];i++) {}
    if (i==BLK_SIZE && !buf[0]) mask|=64;
    if (i==BLK_SIZE && buf[0]==0x39) {
      MemSet(buf,0,BLK_SIZE);
      if (!ClusBlkWrite(dv,buf,4001,1)) mask|=128;
    }
  }
  if (!bd->owning_task && !dv->owning_task && ClusBlkRead(dv,buf,3,1)==4 &&
      buf[0]==0x42 && buf[511]==0x81) mask|=256;
  i=AtaBitmapFault(dv);
  bd->flags=flags;
  "ATA cluster %X bitmap %X DONE\n",mask,i;
}

AtaClusterProbe;
