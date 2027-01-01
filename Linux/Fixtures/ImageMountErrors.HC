// Terry A. Davis's Mount.HC calls BlkDevAdd with an 88-sector offset.
// In DskBlkDev.HC the device counts full sectors. FOpen rounds up.
Bool ShortImage(U8 *data,I64 bytes)
{
  CBlkDev *bd;
  CDrv *dv;
  Bool caught=FALSE,okay=FALSE;
  if (!FileWrite("A:/Short.ISO.C",data,bytes)) return FALSE;
  try MountFile("A:/Short");
  catch {
    caught=Fs->except_ch=='Drv';
    Fs->catch_except=TRUE;
  }
  dv=Let2Drv('M',FALSE);
  if (dv) {
    bd=dv->bd;
    okay=caught && bd->type==BDT_ISO_FILE_READ && !bd->lock_fwding &&
      bd->flags==(BDF_READ_CACHE|BDF_READ_ONLY|BDF_INITIALIZED|BDF_INIT_IN_PROGRESS) &&
      dv->fs_type==FSt_REDSEA && dv->drv_offset==88 &&
      dv->size==bytes/BLK_SIZE-88 && !dv->spc && !dv->root_clus &&
      !bd->locked_flags && !dv->locked_flags && bd->max_blk==bytes/BLK_SIZE-1 &&
      bd->file_dsk && bd->file_dsk->de.size==bytes &&
      bd->file_dsk->max_blk==(bytes+BLK_SIZE-1)/BLK_SIZE-1 &&
      bd->file_dsk->flags==FF_CONTIGUOUS;
    Unmount('M');
  }
  return okay && !Let2Drv('M',FALSE) && DrvNextFreeLet('M')=='M';
}

U0 ImageMountErrors()
{
  I64 bits=0,bytes=128*BLK_SIZE+17;
  CBlkDev *bd,*image;
  CDrv *dv,*slot=blkdev.drvs+'M'-'A';
  CRedSeaBoot *boot;
  U0 (*fmt)(U8,Bool);
  U0 (*invalidate)(CDrv *),(*init_cache)(I64);
  CCacheBlk *(*find)(CDrv *,I64),*cached;
  Bool temporary=!blkdev.cache_base;
  U8 *saved=DirCur,*data=CAlloc(129*BLK_SIZE),*ram=CAlloc(2048*BLK_SIZE);
  U8 *blank=CAlloc(128*BLK_SIZE);
  CRedSeaBoot *sector=blank;
  fmt=&FAT32Fmt;
  invalidate=&DskCacheInvalidate2;
  init_cache=&DskCacheInit;
  find=&DskCacheFind;
  if (DrvNextFreeLet('A')!='A' || DrvNextFreeLet('M')!='M')
    throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->RAM_dsk=ram;
  bd->max_blk=2047;
  bd->drv_offset=88;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A') ||
      Fs->cur_dv->bd!=bd || bd->type!=BDT_RAM || bd->RAM_dsk!=ram)
    throw('RAM');
  // Save a boot record, bitmap and empty root before creating any files.
  MemCpy(data,ram,91*BLK_SIZE);
  boot=data+88*BLK_SIZE;
  boot->sects=40;
  data[127*BLK_SIZE]=0x5A;
  if (temporary) (*init_cache)(0x20000);
  (*invalidate)(slot);
  if (!MountFile("A:/Absent") && !Let2Drv('M',FALSE)) bits|=1;
  if (FileWrite("A:/Bad.ISO.C",blank,128*BLK_SIZE) &&
      !MountFile("A:/Bad") && !Let2Drv('M',FALSE)) bits|=2;
  cached=(*find)(slot,88);
  if (cached && !MemCmp(&cached->body,blank,BLK_SIZE)) bits|=256;
  if (ShortImage(blank,3)) bits|=4;
  if (ShortImage(blank,88*BLK_SIZE)) bits|=8;
  if (ShortImage(blank,88*BLK_SIZE+16)) bits|=16;
  if (cached && (*find)(slot,88)==cached) bits|=512;

  // The rejected boot sector still belongs to the M slot.
  if (FileWrite("A:/Tail.ISO.C",data,bytes) &&
      !MountFile("A:/Tail") && !Let2Drv('M',FALSE)) bits|=1024;
  if (Let2Drv('M',FALSE)) Unmount('M');
  (*invalidate)(slot);
  if (MountFile("A:/Tail")=='M') {
    dv=Let2Drv('M');
    image=dv->bd;
    if (!(*find)(slot,88)) bits|=2048;
    if (dv->size==40 && image->max_blk==127 &&
        image->file_dsk->max_blk==128 && image->file_dsk->de.size==bytes)
      bits|=32;
    if (BlkRead(dv,data,127,1) && *data==0x5A) bits|=64;
    // A successful mount clears the cache. Unmount leaves later reads
    // in it. A different image on M uses that sector during RedSeaInit.
    if (BlkRead(dv,blank,88,1) && sector->sects==40) bits|=4096;
    Unmount('M');
    cached=(*find)(slot,88);
    boot->sects=4;
    if (cached && FileWrite("A:/Small.ISO.C",data,92*BLK_SIZE) &&
        MountFile("A:/Small")=='M') {
      dv=Let2Drv('M');
      if (dv->size==40 && dv->bd->max_blk==91 && !(*find)(slot,88)) bits|=8192;
      if (BlkRead(dv,blank,88,1) && sector->sects==4) bits|=16384;
      Unmount('M');

      // Reading without BDF_READ_CACHE skips both lookup and invalidation.
      cached=(*find)(slot,88);
      image=BlkDevNextFreeSlot('M',BDT_ISO_FILE_READ);
      image->flags&=~BDF_READ_CACHE;
      image->file_dsk_name=AStrNew("A:/Tail.ISO.C");
      image->drv_offset=88;
      if (BlkDevAdd(image,,TRUE,TRUE)) {
        dv=Let2Drv('M');
        if (dv->size==40 && cached && (*find)(slot,88)==cached &&
            BlkRead(dv,blank,88,1) && sector->sects==40) bits|=32768;
        Unmount('M');
      }
    }
  }
  (*invalidate)(slot);
  if (temporary) (*init_cache)(0);
  (*fmt)('A',TRUE);
  if (FileWrite("A:/NoAttr.ISO",data,128*BLK_SIZE) &&
      !MountFile("A:/NoAttr.ISO") && !Let2Drv('M',FALSE) &&
      Fs->except_ch=='File') bits|=128;
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(blank);
  Free(data);
  Free(ram);
  "Image mount errors %X DONE\n",bits;
}
ImageMountErrors;
