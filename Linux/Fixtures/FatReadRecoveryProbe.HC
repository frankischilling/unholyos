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
  Free(dv->cur_fat_blk);
  MemCpy(dv,&saved,sizeof(CDrv));
release:
  BlkDevDel(bd);
done:
  "FAT read recovery %X DONE\n",bits;
}

FatReadRecoveryProbe;
