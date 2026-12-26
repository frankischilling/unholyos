// Terry A. Davis's DskATA.HC writes to the device below the drive caches.
// Use only the private MakeFAT32 writable disk. Put both sectors back.
U0 AtaSectorState()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFAT32Boot br;
  I64 flags,bits=0,blk,writes;
  U8 saved[BLK_SIZE],buffer[BLK_SIZE],data[BLK_SIZE],*edit=buffer;
  U0 (*load)(CDrv *),(*init)(CDrv *),(*drop)(CDrv *);
  Bool (*write)(CDrv *,U8 *,I64,I64);
  Bool temporary=!blkdev.cache_base;
  U0 (*cache)(I64);
  cache=&DskCacheInit;
  load=&DrvFATBlkAlloc;
  init=&FAT32Init;
  drop=&DskCacheInvalidate2;
  write=&ATAWBlks;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA ||
      dv->fs_type!=FSt_FAT32 || dv->fat_blk_dirty || !dv->fis ||
      dv->spc!=2 || dv->drv_offset!=2048 || dv->size!=132130 ||
      dv->fat1!=2080 || dv->file_system_info_sect!=2049)
    goto done;
  ATAReadBlks(bd,&br,dv->drv_offset,1);
  if (br.serial_num!=0x12345678 || MemCmp(br.vol_name,"FATPROBE   ",11))
    goto done;
  flags=bd->flags;
  if (temporary) (*cache)(0x4000);
  bd->flags=(flags|BDF_READ_CACHE)&~BDF_READ_ONLY;
  (*drop)(dv);
  (*load)(dv);
  blk=dv->fat1;
  ATAReadBlks(bd,saved,blk,1);
  if (!MemCmp(saved,dv->cur_fat_blk,BLK_SIZE)) bits|=1;
  MemCpy(edit,saved,BLK_SIZE);
  edit[400]^=1;
  writes=blkdev.write_cnt;
  ATAWriteBlks(bd,edit,blk,1);
  if (blkdev.write_cnt==writes) bits|=2;
  ATAReadBlks(bd,data,blk,1);
  if (!MemCmp(data,edit,BLK_SIZE)) bits|=4;
  if (BlkRead(dv,data,blk,1) && !MemCmp(data,saved,BLK_SIZE)) bits|=8;
  if (!MemCmp(dv->cur_fat_blk,saved,BLK_SIZE)) bits|=16;
  (*drop)(dv);
  (*load)(dv);
  if (!MemCmp(dv->cur_fat_blk,edit,BLK_SIZE)) bits|=32;
  dv->cur_fat_blk[100]^=2;
  dv->fat_blk_dirty|=1;
  writes=blkdev.write_cnt;
  try {
    if ((*write)(dv,saved,blk,1) && blkdev.write_cnt==writes+1) bits|=64;
  } catch
    Fs->catch_except=TRUE;
  if (dv->fat_blk_dirty&1 && dv->cur_fat_blk[100]==(edit(U32 *)[100]^2))
    bits|=128;
  ATAReadBlks(bd,data,blk,1);
  if (!MemCmp(data,saved,BLK_SIZE)) bits|=256;
  dv->fat_blk_dirty=0;
  if (MemCmp(data,saved,BLK_SIZE)) ATAWriteBlks(bd,saved,blk,1);
  (*drop)(dv);
  (*load)(dv);
  if (!MemCmp(dv->cur_fat_blk,saved,BLK_SIZE)) bits|=512;
  blk=dv->file_system_info_sect;
  ATAReadBlks(bd,saved,blk,1);
  if (BlkRead(dv,data,blk,1) && !MemCmp(data,saved,BLK_SIZE) &&
      !MemCmp(dv->fis,saved,BLK_SIZE)) bits|=1024;
  MemCpy(edit,saved,BLK_SIZE);
  edit(CFAT32FileInfoSect *)->most_recently_alloced=256;
  ATAWriteBlks(bd,edit,blk,1);
  if (!MemCmp(dv->fis,saved,BLK_SIZE)) bits|=2048;
  (*init)(dv);
  if (!MemCmp(dv->fis,saved,BLK_SIZE)) bits|=4096;
  (*drop)(dv);
  (*init)(dv);
  if (!MemCmp(dv->fis,edit,BLK_SIZE)) bits|=8192;
  ATAWriteBlks(bd,saved,blk,1);
  (*drop)(dv);
  (*init)(dv);
  if (!MemCmp(dv->fis,saved,BLK_SIZE)) bits|=16384;
  if (!bd->owning_task && !dv->owning_task) bits|=32768;
  (*drop)(dv);
  bd->flags=flags;
  if (temporary) (*cache)(0);
done:
  "ATA sectors %X DONE\n",bits;
}
AtaSectorState;
