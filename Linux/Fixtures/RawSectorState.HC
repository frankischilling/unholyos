// A file removed while caching is off stays in an already cached directory.
I64 RawDirectoryState(CDrv *dv)
{
  I64 bits=0;
  U8 *name="CACHE.TXT";
  U0 (*drop)(CDrv *);
  drop=&DskCacheInvalidate2;
  if (!FileWrite(name,"data",4)) return 0;
  (*drop)(dv);
  if (FileFind(name)) bits|=1;
  dv->bd->flags&=~BDF_READ_CACHE;
  if (Del(name,,,FALSE)==1 && !FileFind(name)) bits|=2;
  dv->bd->flags|=BDF_READ_CACHE;
  if (FileFind(name)) bits|=4;
  (*drop)(dv);
  if (!FileFind(name)) bits|=8;
  return bits;
}

I64 InitSectorState(CDrv *dv,Bool fat)
{
  U0 (*init)(CDrv *),(*drop)(CDrv *);
  CCacheBlk *(*find)(CDrv *,I64);
  U8 *map=dv->bd->RAM_dsk+dv->fat1*BLK_SIZE,old=map[100];
  CFAT32FileInfoSect *info=dv->bd->RAM_dsk+dv->file_system_info_sect*BLK_SIZE;
  I64 bits=0,latest=dv->fat1;
  if (fat) latest=dv->file_system_info_sect;
  if (fat) init=&FAT32Init;
  else init=&RedSeaInit;
  drop=&DskCacheInvalidate2;
  find=&DskCacheFind;
  (*drop)(dv);
  (*init)(dv);
  if ((*find)(dv,dv->drv_offset)) bits|=1;
  if ((*find)(dv,dv->fat1) && (*find)(dv,latest)) bits|=2;
  if (blkdev.cache_ctrl->last_lru==(*find)(dv,latest)) bits|=4;
  map[100]^=1;
  if (fat) info->most_recently_alloced=59;
  else dv->bd->RAM_dsk(CRedSeaBoot *)->root_clus++;
  dv->fat_blk_dirty|=1;
  DrvLock(dv);
  (*init)(dv);
  if (!dv->fat_blk_dirty && !dv->cur_fat_blk_num && dv->cur_fat_blk(U8 *)[100]==old)
    bits|=8;
  if (fat && dv->fis->most_recently_alloced==37 ||
      !fat && dv->root_clus+1==dv->bd->RAM_dsk(CRedSeaBoot *)->root_clus)
    bits|=16;
  if (dv->owning_task==Fs && dv->bd->owning_task==Fs) bits|=32;
  DrvUnlock(dv);
  (*drop)(dv);
  (*init)(dv);
  if (dv->cur_fat_blk(U8 *)[100]==map[100] && !dv->owning_task &&
      !dv->bd->owning_task)
    bits|=64;
  if (fat && dv->fis->most_recently_alloced==59 ||
      !fat && dv->root_clus==dv->bd->RAM_dsk(CRedSeaBoot *)->root_clus)
    bits|=128;
  return bits;
}

// Kernel/BlkDev/DskBlk.HC updates the block cache. DskDrv.HC owns
// the separate working sector and FileSysFAT.HC owns the FSInfo copy.
I64 RawSectorState(Bool fat,I64 *_init)
{
  I64 letter=DrvNextFreeLet('A'),bits=0,blk;
  Bool temporary=!blkdev.cache_base;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CFreeLst *head;
  U8 *saved=DirCur,*ram,*original=MAlloc(BLK_SIZE),*edit=MAlloc(BLK_SIZE),
     *check=MAlloc(BLK_SIZE);
  U0 (*fmt)(U8,Bool),(*init)(CDrv *),(*load)(CDrv *),(*clean)(CDrv *,I64);
  U0 (*drop)(CDrv *),(*build)(CDrv *);
  U0 (*cache)(I64);
  cache=&DskCacheInit;
  drop=&DskCacheInvalidate2;
  build=&RedSeaFreeLstBuild;
  fmt=&FAT32Fmt;
  init=&FAT32Init;
  load=&DrvFATBlkAlloc;
  clean=&DrvFATBlkClean;
  if (temporary) (*cache)(0x4000);
  bd->max_blk=1023;
  ram=bd->RAM_dsk=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    if (fat) (*fmt)(letter,TRUE);
    (*drop)(dv);
    bd->flags|=BDF_READ_CACHE;
    (*load)(dv);
    if (!fat && !dv->next_free) (*build)(dv);
    blk=dv->fat1;
    head=dv->next_free;
    if (dv->cur_fat_blk && !dv->cur_fat_blk_num &&
        BlkRead(dv,original,blk,1) && !MemCmp(original,dv->cur_fat_blk,BLK_SIZE))
      bits|=1;
    MemCpy(edit,original,BLK_SIZE);
    edit[100]^=1;
    if (BlkWrite(dv,edit,blk,1) && !MemCmp(ram+blk*BLK_SIZE,edit,BLK_SIZE) &&
        BlkRead(dv,check,blk,1) && !MemCmp(check,edit,BLK_SIZE))
      bits|=2;
    if (!MemCmp(dv->cur_fat_blk,original,BLK_SIZE) && !dv->fat_blk_dirty &&
        head==dv->next_free)
      bits|=4;
    (*load)(dv);
    if (!MemCmp(dv->cur_fat_blk,edit,BLK_SIZE)) bits|=8;
    dv->cur_fat_blk[25]^=2;
    dv->fat_blk_dirty|=1;
    if (BlkWrite(dv,original,blk,1) &&
        !MemCmp(ram+blk*BLK_SIZE,original,BLK_SIZE) &&
        dv->cur_fat_blk[25]==(edit(U32 *)[25]^2) && dv->fat_blk_dirty&1)
      bits|=16;
    BlkWriteZero(dv,blk,1);
    MemSet(check,0,BLK_SIZE);
    if (!MemCmp(ram+blk*BLK_SIZE,check,BLK_SIZE) && dv->fat_blk_dirty&1 &&
        dv->cur_fat_blk[25]==(edit(U32 *)[25]^2))
      bits|=32;
    MemCpy(dv->cur_fat_blk,original,BLK_SIZE);
    (*clean)(dv,3);
    if (!dv->fat_blk_dirty && !MemCmp(original,ram+blk*BLK_SIZE,BLK_SIZE) &&
        !MemCmp(original,ram+dv->fat2*BLK_SIZE,BLK_SIZE))
      bits|=64;
    if (!dv->owning_task && !bd->owning_task) bits|=128;
    blk=1023;
    MemSet(edit,0x34,BLK_SIZE);
    BlkWrite(dv,edit,blk,1);
    bd->flags&=~BDF_READ_CACHE;
    BlkWriteZero(dv,blk,1);
    if (BlkRead(dv,check,blk,1) && !*check && !ram[blk*BLK_SIZE]) bits|=256;
    bd->flags|=BDF_READ_CACHE;
    if (BlkRead(dv,check,blk,1) && !MemCmp(check,edit,BLK_SIZE)) bits|=512;
    (*drop)(dv);
    if (BlkRead(dv,check,blk,1) && !*check) bits|=1024;
    *_init=RawDirectoryState(dv)<<8;
    if (fat) {
      blk=dv->file_system_info_sect;
      MemCpy(original,dv->fis,BLK_SIZE);
      MemCpy(edit,original,BLK_SIZE);
      edit(CFAT32FileInfoSect *)->most_recently_alloced=37;
      if (BlkWrite(dv,edit,blk,1) && !MemCmp(dv->fis,original,BLK_SIZE) &&
          !MemCmp(ram+blk*BLK_SIZE,edit,BLK_SIZE))
        bits|=2048;
      (*init)(dv);
      if (!MemCmp(dv->fis,edit,BLK_SIZE)) bits|=4096;
    }
    *_init|=InitSectorState(dv,fat);
    (*drop)(dv);
    Cd(saved);
    BlkDevDel(bd);
  }
  if (temporary) (*cache)(0);
  Free(ram);
  Free(saved);
  Free(check);
  Free(original);
  Free(edit);
  return bits;
}

U0 RawSectors()
{
  I64 red=0,fat=0,a,b;
  a=RawSectorState(FALSE,&red);
  b=RawSectorState(TRUE,&fat);
  "Raw sectors %X %X %X %X DONE\n",a,b,red,fat;
}
RawSectors;
