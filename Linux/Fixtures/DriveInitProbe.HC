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

// The last cluster maps to bit 4095 in the second bitmap sector.
I64 RedSeaTail(CDrv *dv)
{
  CDrv scan;
  CBlkDev bd;
  CRedSeaBoot *br;
  U0 (*init)(CDrv *),(*select)(CDrv *,I64,I64);
  U8 *stk=GetRSP;
  I64 bits=0;

  MemCpy(&scan,dv,sizeof(CDrv));
  MemCpy(&bd,dv->bd,sizeof(CBlkDev));
  scan.bd=&bd;
  scan.next_free=scan.last_free=NULL;
  scan.fis=NULL;
  scan.cur_fat_blk=NULL;
  scan.drv_offset=bd.drv_offset=88;
  scan.size=8195;
  bd.flags=BDF_INITIALIZED;
  bd.max_blk=scan.drv_offset+scan.size-1;
  bd.RAM_dsk=CAlloc((bd.max_blk+1)*BLK_SIZE);
  br=bd.RAM_dsk+88*BLK_SIZE;
  br->signature=MBR_PT_REDSEA;
  br->signature2=0xAA55;
  br->drv_offset=88;
  br->sects=8194;
  br->bitmap_sects=2;
  br->root_clus=91;
  bd.RAM_dsk[91*BLK_SIZE-1]=128;
  init=&RedSeaInit;
  select=&DrvFATBlkSet;
  try {
    (*init)(&scan);
    if (scan.data_area==90 && scan.size==8194 && scan.root_clus==91 &&
        scan.fat1==89 && scan.fat2==89 && !scan.cur_fat_blk_num)
      bits|=1;
    (*select)(&scan,scan.drv_offset+scan.size-1,3);
    if (scan.cur_fat_blk_num==1 && Bt(scan.cur_fat_blk,4095)) bits|=2;
  } catch {
    Fs->catch_except=TRUE;
  }
  if (!bd.owning_task && !scan.owning_task && GetRSP==stk) bits|=4;
  Free(scan.cur_fat_blk);
  Free(bd.RAM_dsk);
  return bits;
}

U0 DriveInitProbe()
{
  CDrv *c=Let2Drv('C',FALSE),*b=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 fat=0,red=0,tail=0;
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
  if (b && b->fs_type==FSt_REDSEA && b->bd->type==BDT_RAM) {
    red=InitAgain(b,FALSE);
    tail=RedSeaTail(b);
  }
  if (c && c->fs_type==FSt_FAT32 && c->spc==2 &&
        c->drv_offset==2048 && c->size==132130)
    fat=InitAgain(c,TRUE);
  "Drive init %X %X %X DONE\n",red,fat,tail;
}

DriveInitProbe;
