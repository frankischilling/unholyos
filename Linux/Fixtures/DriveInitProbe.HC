// Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC and FileSysRedSea.HC.
// Run only on a snapshot of the private MakeFAT32 writable fixture.
I64 InitAgain(CDrv *dv,Bool fat)
{
  U0 (*init)(CDrv *);
  I64 bits=0,root=dv->root_clus,data=dv->data_area,first=dv->fat1,second=dv->fat2;
  U8 *stk=GetRSP,sector[BLK_SIZE];
  if (fat) init=&FAT32Init;
  else init=&RedSeaInit;
  if (!BlkRead(dv,sector,first,1) || !DrvLock(dv)) return 0;
  dv->root_clus=0;
  dv->data_area=0;
  dv->fat1=dv->fat2=0;
  dv->spc=7;
  (*init)(dv);
  if (dv->owning_task==Fs && GetRSP==stk) bits|=1;
  DrvUnlock(dv);
  if (dv->root_clus==root && dv->data_area==data &&
      dv->fat1==first && dv->fat2==second && dv->spc==1+fat) bits|=2;
  if (!dv->fat_blk_dirty && !dv->cur_fat_blk_num && dv->cur_fat_blk &&
      !MemCmp(sector,dv->cur_fat_blk,BLK_SIZE)) bits|=4;
  (*init)(dv);
  if (!dv->owning_task && (!fat || (dv->fis &&
      dv->file_system_info_sect==dv->drv_offset+1 &&
      BlkRead(dv,sector,dv->file_system_info_sect,1) &&
      !MemCmp(dv->fis,sector,BLK_SIZE)))) bits|=8;
  return bits;
}

U0 DriveInitProbe()
{
  CDrv *c=Let2Drv('C',FALSE),*b=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 fat=0,red=0;
  if (!c) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    c=Let2Drv('C',FALSE);
  }
  if (!b) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) b=Let2Drv('B',FALSE);
  }
  if (b && b->fs_type==FSt_REDSEA && b->bd->type==BDT_RAM)
    red=InitAgain(b,FALSE);
  if (c && c->fs_type==FSt_FAT32 && c->spc==2 &&
        c->drv_offset==2048 && c->size==132130)
    fat=InitAgain(c,TRUE);
  "Drive init %X %X DONE\n",red,fat;
}

DriveInitProbe;
