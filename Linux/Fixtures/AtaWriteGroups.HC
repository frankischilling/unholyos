// The one-shot write fault is 70 sectors into this command. Keep
// it before the last data phase, even on a disk with max_writes=1.
U0 AtaWriteGroups()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U8 *saved,*src,*out;
  I64 i,flags,limit,blk,bytes=128*BLK_SIZE,bits=0,writes;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA ||
      dv->drv_offset!=2048 || dv->size!=132130) return;
  flags=bd->flags;
  limit=bd->max_writes;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  blk=dv->drv_offset+dv->size-512;
  saved=MAlloc(bytes);
  src=MAlloc(bytes);
  out=MAlloc(bytes);
  for (i=0;i<bytes;i++) src[i]=i*13+(i>>9)+17;
  ATAReadBlks(bd,saved,blk,128);
  bd->max_writes=128;
  writes=blkdev.write_cnt;
  if (BlkWrite(dv,src,blk,128) && blkdev.write_cnt==writes+128) bits|=1;
  ATAReadBlks(bd,out,blk,128);
  if (!MemCmp(src,out,bytes)) bits|=2;
  bd->max_writes=32;
  if (BlkWrite(dv,saved,blk,128) && blkdev.write_cnt==writes+256) bits|=4;
  ATAReadBlks(bd,out,blk,128);
  if (!MemCmp(saved,out,bytes) && !bd->owning_task && !dv->owning_task) bits|=8;
  bd->flags=flags;
  bd->max_writes=limit;
  Free(saved);
  Free(src);
  Free(out);
  "ATA groups %X DONE\n",bits;
}

AtaWriteGroups;
