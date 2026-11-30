U0 DskPrtProbe()
{
  CBlkDev *bd;
  CDrv *dv;
  I64 i,total=0,res=0,flags;
  if (!Let2Drv('C',FALSE)) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    if (!BlkDevAdd(bd,,FALSE,FALSE)) {
      bd=BlkDevNextFreeSlot('C',BDT_ATA);
      bd->base0=0x1F0;
      bd->base1=0x3F4;
      bd->unit=0;
      if (BlkDevAdd(bd,,TRUE,TRUE)!=1) goto done;
      flags=bd->flags;
      bd->flags&=~BDF_READ_ONLY;
      total=DskPrt('C',0.25,0.25,0.25,0.25);
      bd->flags=flags;
      if (!total) {
        dv=Let2Drv('C',FALSE);
        if (dv && dv->bd==bd && dv->fs_type==FSt_REDSEA &&
            !dv->drv_offset && dv->size==64260) res|=1;
        if (!Let2Drv('D',FALSE)) res|=2;
        if (!Let2Drv('E',FALSE)) res|=4;
        if (!Let2Drv('F',FALSE)) res|=8;
        "DskPrt rollback %02X DONE\n",res;
        return;
      }
    } else
      total=bd->max_blk+1;
  } else {
    bd=Let2BlkDev('C',FALSE);
    total=bd->max_blk+1;
  }
  for (i=0;i<4;i++) {
    dv=Let2Drv('C'+i,FALSE);
    if (dv && dv->bd==bd && dv->fs_type==FSt_FAT32 &&
        dv->drv_offset==i*16065+63 && dv->size==16002 &&
        dv->prt_num==i+(i==3) && dv->root_clus==2 && dv->spc==1)
      res|=1<<i;
  }
  Cd("T:/Home");
done:
  "DskPrt %d %02X DONE\n",total,res;
}
DskPrtProbe;
