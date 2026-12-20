// Retry the sector selection from Terry A. Davis's Kernel/BlkDev/DskDrv.HC.
// All temporary geometry and FAT sectors belong to a new scratch RAM device.
I64 FatReadSelect(CDrv *dv,I64 c,I64 copy)
{
  U0 (*select)(CDrv *drive,I64 cluster,I64 selector);
  I64 error=0;
  select=&DrvFATBlkSet;
  try {
    (*select)(dv,c,copy);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

I64 FatReadWalk(CDrv *dv,I64 *result)
{
  I64 error=0;
  try {
    *result=ClusNumNext(dv,130,2);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

I64 FAT_DROP_MARK=0x13579;
I64 fat_drop_ready,fat_drop_armed;
U32 *fat_drop_primary;

U0 FatDropAfterWrite(CBlkDev *bd)
{
  fat_drop_ready=1;
  while (!fat_drop_armed || *fat_drop_primary!=FAT_DROP_MARK) Yield;
  bd->RAM_dsk=NULL;
}

I64 FatMirrorRetry(CDrv *dv,U8 *backing)
{
  CBlkDev *bd=dv->bd;
  U32 *fat=backing(U32 *);
  U0 (*clean)(CDrv *drive,I64 selector);
  CTask *watcher;
  I64 bits=0,waits=0;
  clean=&DrvFATBlkClean;
  if (FatReadSelect(dv,2,0)) return 0;
  fat_drop_primary=fat+8*128+2;
  fat[12*128+2]=124;
  fat_drop_ready=fat_drop_armed=0;
  watcher=Spawn(&FatDropAfterWrite,bd,"Drop backing",0,Fs);
  if (!watcher) return 0;
  while (!fat_drop_ready && waits++<10000) Yield;
  if (fat_drop_ready) {
    dv->cur_fat_blk[2]=FAT_DROP_MARK;
    dv->fat_blk_dirty=1;
    fat_drop_armed=1;
    if (FatReadSelect(dv,130,0)=='Drv' && !bd->RAM_dsk &&
        *fat_drop_primary==FAT_DROP_MARK && fat[12*128+2]==124)
      bits|=1;
    if (!dv->cur_fat_blk_num && dv->fat_blk_dirty==1 &&
        dv->cur_fat_blk[2]==FAT_DROP_MARK && !dv->owning_task && !bd->owning_task)
      bits|=2;
  }
  if (TaskValidate(watcher)) Kill(watcher);
  bd->RAM_dsk=backing;
  if (bits==3) {
    (*clean)(dv,1);
    if (fat[12*128+2]==FAT_DROP_MARK && !dv->fat_blk_dirty &&
        !FatReadSelect(dv,130,0) && dv->cur_fat_blk[2]==132)
      bits|=4;
  }
  return bits;
}

U0 FatReadRecoveryProbe()
{
  CBlkDev *bd;
  CDrv *dv;
  U0 (*alloc)(CDrv *drive);
  U8 *backing;
  U32 *fat;
  CDrv saved;
  I64 bits=0,c=-1;
  alloc=&DrvFATBlkAlloc;
  if (Let2Drv('A',FALSE)) goto done;
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  BlkDevAdd(bd,,FALSE,TRUE);
  dv=Let2Drv('A',FALSE);
  if (!dv || dv->bd!=bd || !(backing=bd->RAM_dsk)) goto release;
  // Keep data and free-list state from RedSea out of the FAT32 test.
  MemCpy(&saved,dv,sizeof(CDrv));
  dv->cur_fat_blk=NULL;
  dv->fs_type=FSt_FAT32;
  dv->spc=1;
  dv->fat1=8;
  dv->fat2=12;
  dv->data_area=14;
  fat=backing(U32 *);
  fat[8*128+2]=55;
  fat[9*128+2]=132;
  fat[9*128+4]=0x0FFFFFF8;
  fat[13*128+2]=131;
  fat[13*128+3]=133;
  (*alloc)(dv);
  if (dv->cur_fat_blk[2]==55) bits|=1;
  bd->RAM_dsk=NULL;
  if (FatReadSelect(dv,130,0)=='Drv' && dv->cur_fat_blk_num==1)
    bits|=2;
  if (FatReadSelect(dv,130,0)=='Drv' && dv->cur_fat_blk_num==1)
    bits|=256;
  if (FatReadWalk(dv,&c)=='Drv' && c==-1) bits|=4;
  bd->RAM_dsk=backing;
  if (!FatReadSelect(dv,130,1) && dv->cur_fat_blk[2]==131) bits|=8;
  if (!FatReadSelect(dv,130,0) && ClusNumNext(dv,130,2)==133)
    bits|=16;
  if (!FatReadSelect(dv,2,0) && dv->cur_fat_blk[2]==55) bits|=32;
  bd->RAM_dsk=NULL;
  FatReadSelect(dv,130,1);
  bd->RAM_dsk=backing;
  c=0;
  if (!FatReadWalk(dv,&c) && c==-1 && dv->cur_fat_blk[2]==132)
    bits|=64;
  if (!dv->owning_task && !bd->owning_task) bits|=128;
  bits|=FatMirrorRetry(dv,backing)<<9;
  Free(dv->cur_fat_blk);
  MemCpy(dv,&saved,sizeof(CDrv));
release:
  BlkDevDel(bd);
done:
  "FAT read recovery %X DONE\n",bits;
}

FatReadRecoveryProbe;
