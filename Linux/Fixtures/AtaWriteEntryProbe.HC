// Raw entries in Terry A. Davis's Kernel/BlkDev/DskATA.HC.
// The whole-device runner owns this 12000-sector test image.
Bool AtaWriteSymbol(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

U0 AtaWriteEntryProbe()
{
  CDrv *dv=Let2Drv('C',FALSE),*dvd=Let2Drv('T');
  CBlkDev *bd;
  Bool (*write)(CDrv *,U8 *,I64,I64);
  I64 flags,limit,bits=0,i,writes,bytes=5*BLK_SIZE;
  U8 *saved,*pattern,*buf,*stk=GetRSP;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || dv->drv_offset!=3 ||
        dv->size!=11997 || bd->max_blk!=11999) return;
  write=&ATAWBlks;
  if (AtaWriteSymbol("ATAWBlks",&ATAWBlks) &&
        AtaWriteSymbol("ATAPIWriteBlks",&ATAPIWriteBlks)) bits|=1;
  if ((*write)(dv,NULL,0,0) && (*write)(dv,NULL,0,-1)) bits|=2;
  saved=MAlloc(bytes);
  pattern=MAlloc(bytes);
  buf=MAlloc(bytes);
  flags=bd->flags;
  limit=bd->max_writes;
  bd->flags&=~BDF_READ_ONLY;
  bd->max_writes=2;
  for (i=0;i<bytes;i++) pattern[i]=i*19+(i>>9)+5;
  ATAReadBlks(bd,saved,7000,5);
  BlkDevLock(bd);
  writes=blkdev.write_cnt;
  if ((*write)(dv,pattern,7000,5) && blkdev.write_cnt==writes+5 &&
        bd->flags&BDF_LAST_WAS_WRITE) bits|=4;
  if (!BlkDevLock(bd)) bits|=8;
  BlkDevUnlock(bd);
  ATAReadBlks(bd,buf,7000,5);
  if (!MemCmp(buf,pattern,bytes)) bits|=16;
  if ((*write)(dv,saved,7000,5) && !bd->owning_task) bits|=32;
  bd->max_writes=limit;
  bd->flags=flags;
  Free(saved);
  Free(pattern);
  Free(buf);
  // Zero blocks exercise the optical ready and sync calls without writing media.
  BlkDevLock(dvd->bd);
  if ((*write)(dvd,NULL,0,0) && !BlkDevLock(dvd->bd)) bits|=64;
  BlkDevUnlock(dvd->bd);
  if (GetRSP==stk) bits|=128;
  "ATA write entry %X DONE\n",bits;
}

AtaWriteEntryProbe;
