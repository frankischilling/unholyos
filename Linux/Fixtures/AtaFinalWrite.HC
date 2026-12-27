// The runner owns a 12,000-sector disk. In the second pass every
// write to 4001 ends with ERR after the controller took the data.
U0 AtaFinalWrite()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U8 *src,*out;
  I64 bits=0,n,flags,writes,expected=0;
  Bool refused,temporary=!blkdev.cache_base;
  U0 (*cache)(I64),(*drop)(CDrv *);
  cache=&DskCacheInit;
  drop=&DskCacheInvalidate2;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || bd->max_blk!=11999 ||
      dv->drv_offset!=3 || dv->size!=11997) return;
  flags=bd->flags;
  if (temporary) (*cache)(0x4000);
  bd->flags=(flags|BDF_READ_CACHE)&~BDF_READ_ONLY;
  (*drop)(dv);
  src=MAlloc(3*BLK_SIZE);
  out=MAlloc(3*BLK_SIZE);
  MemSet(src,0x6B,3*BLK_SIZE);
  if (bd->max_writes==1) bits|=1;
  MemSet(out,0,BLK_SIZE);
  BlkRead(dv,out,4001,1);
  writes=blkdev.write_cnt;
  ATAWriteBlks(bd,src,4001,1);
  if (blkdev.write_cnt==writes && bd->flags&BDF_LAST_WAS_WRITE) bits|=2;
  MemSet(out,0x7B,BLK_SIZE);
  if (BlkRead(dv,out,4001,1) && !out[0] && !out[511]) bits|=256;
  ATAReadBlks(bd,out,4001,1);
  refused=!out[0];
  if (!refused) expected=0x6B;
  for (n=0;n<BLK_SIZE && out[n]==expected;n++) {}
  if (n==BLK_SIZE) bits|=4;
  MemSet(src,0x35,BLK_SIZE);
  if (BlkWrite(dv,src,4001,3)) bits|=8;
  if (blkdev.write_cnt==writes+3 && bd->flags&BDF_LAST_WAS_WRITE) bits|=16;
  // BlkWrite adds the caller's buffer to the read cache even when
  // the disk signaled ERR after taking the last word.
  if (BlkRead(dv,out,4001,3) && !MemCmp(src,out,3*BLK_SIZE)) bits|=512;
  ATAReadBlks(bd,out,4001,3);
  if (refused) MemSet(src,0,BLK_SIZE);
  if (!MemCmp(src,out,3*BLK_SIZE)) bits|=32;
  MemSet(src,0,3*BLK_SIZE);
  if (BlkWrite(dv,src,4001,3) && blkdev.write_cnt==writes+6) bits|=64;
  if (!bd->owning_task && !dv->owning_task && bd->flags&BDF_LAST_WAS_WRITE) bits|=128;
  (*drop)(dv);
  bd->flags=flags;
  if (temporary) (*cache)(0);
  Free(src);
  Free(out);
  "ATA final %X %d DONE\n",bits,refused;
}

AtaFinalWrite;
