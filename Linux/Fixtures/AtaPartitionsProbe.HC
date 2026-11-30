Bool AtaPartitionPayload(U8 *name)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==2501 && data[0]==1 && data[1]==38;
  Free(data);
  return okay;
}

U0 AtaPartitionsProbe()
{
  CBlkDev *bd;
  CDrv *primary,*first,*last;
  I64 res=0,flags,size;
  U8 *buf,*data,*name="E:/Logical.TXT";
  if (!Let2Drv('C',FALSE)) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
  }
  primary=Let2Drv('C',FALSE);
  first=Let2Drv('D',FALSE);
  last=Let2Drv('E',FALSE);
  if (!primary || !first || !last) goto done;
  if (primary->drv_offset==2048 && first->drv_offset==134241 &&
      last->drv_offset==266434 && primary->prt_num==0 &&
      first->prt_num==2 && last->prt_num==4 &&
      primary->size==132130 && first->size==132130 && last->size==132130 &&
      primary->bd==first->bd && first->bd==last->bd)
    res|=1;
  if (AtaPartitionPayload("C:/FRAG.BIN") && AtaPartitionPayload("D:/FRAG.BIN"))
    res|=2;
  bd=last->bd;
  flags=bd->flags;
  buf=CAlloc(BLK_SIZE);
  if (BlkRead(last,buf,last->drv_offset,1) && buf[0]==0x42) {
    bd->flags&=~BDF_READ_ONLY;
    Fmt('E',TRUE,FALSE);
    if (last->fs_type==FSt_UNKNOWN &&
        BlkRead(last,buf,last->drv_offset,1) && buf[0]==0x42)
      res|=4;
    Free(buf);
    bd->flags=flags;
    "Cyclic ATA layout %02X\n",res;
    return;
  }
  Free(buf);
  if (!FileFind(name) && last->fs_type==FSt_UNKNOWN) {
    bd->flags&=~BDF_READ_ONLY;
    Fmt('E',TRUE,FALSE);
    if (last->fs_type==FSt_FAT32 && FileWrite(name,"logical FAT32",13)) res|=4;
    Cd("T:/Home");
  } else if (last->fs_type==FSt_FAT32 && FileFind(name))
    res|=4;
  bd->flags=flags;
  data=FileRead(name,&size);
  if (data && size==13 && !MemCmp(data,"logical FAT32",13)) res|=8;
  Free(data);
  if (last->fs_type==FSt_FAT32 && last->root_clus==2 && last->spc==1 &&
      AtaPartitionPayload("D:/FRAG.BIN")) res|=16;
done:
  "Logical ATA layout %02X\n",res;
}
AtaPartitionsProbe;
