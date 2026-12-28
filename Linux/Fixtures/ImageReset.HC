// Locking a mounted image reaches the RAM controller. A reset belongs
// to that controller. A read satisfied by the outer cache stops there.
I64 image_reset_bits;

Bool ImageReset(CDrv *inner,CDrv *outer,U8 *buf,U8 *out)
{
  CDrv *base=outer->bd->file_dsk->dv;
  CBlkDev *a=outer->bd,*b=inner->bd,*bd=base->bd;
  I64 bits=0,af,bf,base_num,outer_num,inner_num;
  Bool res;
  a->flags|=BDF_READ_CACHE;
  if (!BlkWrite(inner,buf,170,2) || !DrvLock(inner)) return FALSE;
  if (inner->owning_task==Fs && bd->owning_task==Fs &&
      !a->owning_task && !b->owning_task) bits|=1;
  af=a->flags;
  bf=b->flags;
  base_num=base->cur_fat_blk_num;
  outer_num=outer->cur_fat_blk_num;
  inner_num=inner->cur_fat_blk_num;
  LBts(&base->fat_blk_dirty,0);
  LBts(&outer->fat_blk_dirty,0);
  LBts(&inner->fat_blk_dirty,0);
  if (DrvUnlock(inner,TRUE) && !bd->owning_task && !inner->owning_task &&
      !(bd->flags&(BDF_INITIALIZED|BDF_INIT_IN_PROGRESS))) bits|=2;
  if (a->flags==af && b->flags==bf) bits|=4;
  if (base->cur_fat_blk_num==base_num && Bt(&base->fat_blk_dirty,0)) bits|=8;
  if (outer->cur_fat_blk_num==outer_num && Bt(&outer->fat_blk_dirty,0)) bits|=16;
  if (inner->cur_fat_blk_num==inner_num && Bt(&inner->fat_blk_dirty,0)) bits|=32;
  LBtr(&outer->fat_blk_dirty,0);
  LBtr(&inner->fat_blk_dirty,0);
  a->file_dsk->fblk_num=b->file_dsk->fblk_num=0;
  MemSet(out,0,1024);
  res=BlkRead(inner,out,170,2);
  if (res && !MemCmp(buf,out,1024)) bits|=64;
  if (!a->file_dsk->fblk_num && b->file_dsk->fblk_num==172) bits|=128;
  if (!(bd->flags&BDF_INITIALIZED) && Bt(&base->fat_blk_dirty,0)) bits|=256;
  a->flags&=~BDF_READ_CACHE;
  MemSet(out,0,1024);
  res=BlkRead(inner,out,170,2);
  if (!Bt(&base->fat_blk_dirty,0)) bits|=4096;
  LBtr(&base->fat_blk_dirty,0);
  if (res && !MemCmp(buf,out,1024)) bits|=512;
  if (bd->flags&BDF_INITIALIZED && a->file_dsk->fblk_num &&
      b->file_dsk->fblk_num==172) bits|=1024;
  if (base->cur_fat_blk_num==0 && a->flags==(af&~BDF_READ_CACHE) &&
      b->flags==bf) bits|=2048;
  image_reset_bits=bits;
  return TRUE;
}

ImageTransfers(&ImageReset);
"Image reset %X DONE\n",image_reset_bits;
