I64 FatProtectedWrite(CDrv *dv,U8 *buf,I64 c,I64 count,Bool whole=FALSE)
{
  I64 error=0;
  try {
    if (whole)
      ClusWrite(dv,buf,c,count);
    else
      ClusBlkWrite(dv,buf,c,count);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

I64 FatProtectedLinks(CDrv *dv)
{
  CBlkDev *bd=dv->bd;
  I64 flags=bd->flags,saved=dv->fis->most_recently_alloced,i,c,error,res=0;
  U32 a[128],b[128];
  U0 (*release)(CDrv *drive,I64 cluster);
  U0 (*clean)(CDrv *drive,I64 copy);
  release=&FAT32FreeClus;
  clean=&DrvFATBlkClean;
  if (!BlkRead(dv,a,dv->fat1,1) || !BlkRead(dv,b,dv->fat2,1) ||
      a[16] || a[17] || b[16] || b[17]) return 0;
  bd->flags&=~(BDF_READ_CACHE|BDF_READ_ONLY_OVERRIDE);
  dv->fis->most_recently_alloced=15;
  for (i=0;i<4;i++) {
    error=c=0;
    if (i==1) DrvLock(dv);
    if (i==3) BreakLock;
    try {
      if (i>=2)
        (*release)(dv,16);
      else
        c=ClusAlloc(dv,0,2,i);
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error=='BlkDev' && !c && !dv->cur_fat_blk_num && dv->fat_blk_dirty &&
        dv->fis->most_recently_alloced==15 && Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)==(i==3) &&
        (i==1 && dv->owning_task==Fs && bd->owning_task==Fs ||
         i!=1 && !dv->owning_task && !bd->owning_task)) res|=1<<i;
    if (i==1) DrvUnlock(dv);
    if (i==3) BreakUnlock;
    if (dv->cur_fat_blk[16]==17*(i<2) &&
        dv->cur_fat_blk[17]==0x0FFFFFFF*(i<2) &&
        BlkRead(dv,a,dv->fat1,1) && BlkRead(dv,b,dv->fat2,1) &&
        a[16]==17*(i==2) && a[16]==b[16] && a[17]==b[17]) res|=16<<i;
    bd->flags|=BDF_READ_ONLY_OVERRIDE;
    (*clean)(dv,3);
    if (!dv->fat_blk_dirty && BlkRead(dv,a,dv->fat1,1) &&
        BlkRead(dv,b,dv->fat2,1) && a[16]==dv->cur_fat_blk[16] &&
        a[17]==dv->cur_fat_blk[17] && a[16]==b[16] && a[17]==b[17]) res|=256<<i;
    if (!i) (*release)(dv,16);
    bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  }
  dv->fis->most_recently_alloced=saved;
  bd->flags=flags;
  return res;
}

U0 Fat32ClusterProtectProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 bits=0,flags,bad;
  U8 *original=MAlloc(4*BLK_SIZE),*buf=MAlloc(4*BLK_SIZE),
      *out=MAlloc(4*BLK_SIZE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      ClusNumNext(dv,5)!=12 || ClusNumNext(dv,12)!=7 ||
      ClusRead(dv,original,5,2)!=7)
    goto done;
  bits|=1;
  bd=dv->bd;
  flags=bd->flags;
  bad=(dv->drv_offset+dv->size-dv->data_area+dv->spc-1)/dv->spc;
  MemSet(buf,0xA7,4*BLK_SIZE);
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (FatProtectedWrite(dv,buf,5,3)=='BlkDev' &&
      !dv->owning_task && !bd->owning_task)
    bits|=2;
  if (FatProtectedWrite(dv,buf,bad,1)=='BlkDev' &&
      !dv->owning_task && !bd->owning_task)
    bits|=4;
  if (DrvLock(dv)) {
    if (FatProtectedWrite(dv,buf,5,1,TRUE)=='BlkDev' &&
        dv->owning_task==Fs && bd->owning_task==Fs)
      bits|=8;
    DrvUnlock(dv);
  }
  if (ClusBlkWrite(dv,buf,5,0)==5 &&
      ClusRead(dv,out,5,2)==7 && !MemCmp(out,original,4*BLK_SIZE))
    bits|=16;
  if (FatProtectedWrite(dv,buf,-1,1)=='Drv' &&
      !dv->owning_task && !bd->owning_task)
    bits|=32;
  if (dv->fis) bits|=FatProtectedLinks(dv)<<8;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (ClusBlkWrite(dv,buf,5,3)==7 && ClusRead(dv,out,5,2)==7 &&
      !MemCmp(out,buf,3*BLK_SIZE) &&
      !MemCmp(out+3*BLK_SIZE,original+3*BLK_SIZE,BLK_SIZE))
    bits|=64;
  if (ClusBlkWrite(dv,original,5,3)==7 &&
      ClusRead(dv,out,5,2)==7 && !MemCmp(out,original,4*BLK_SIZE))
    bits|=128;
  bd->flags=flags;
done:
  Free(out);
  Free(buf);
  Free(original);
  "FAT32 cluster protection %02X DONE\n",bits;
}
Fat32ClusterProtectProbe;
