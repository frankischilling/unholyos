#assert sizeof(CMBRPrt)==16
#assert offset(CMBRPrt.offset)==8
#assert sizeof(CMasterBoot)==512
#assert offset(CMasterBoot.p)==446
#assert offset(CMasterBoot.signature)==510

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
  CMasterBoot mbr;
  I64 res=0,flags,size;
  U8 *buf,*data,*name="E:/Logical.TXT";
  MemSet(&mbr,0,BLK_SIZE);
  mbr.p[2].offset=0x12345678;
  if ((&mbr)(U8 *)[486]!=0x78 || (&mbr)(U8 *)[489]!=0x12) goto done;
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
      primary->size==132130 && first->size==132130 && last->size==16002 &&
      primary->bd==first->bd && first->bd==last->bd)
    res|=1;
  if (AtaPartitionPayload("C:/FRAG.BIN") && AtaPartitionPayload("D:/FRAG.BIN"))
    res|=2;
  bd=last->bd;
  flags=bd->flags;
  buf=CAlloc(BLK_SIZE);
  if (BlkRead(last,buf,last->drv_offset,1) && buf[0]==0x42) {
    if (!BlkDevAdd(bd,,FALSE,TRUE) && Let2Drv('C',FALSE)==primary &&
        Let2Drv('D',FALSE)==first && Let2Drv('E',FALSE)==last &&
        AtaPartitionPayload("D:/FRAG.BIN")) res|=8;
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
  if (BlkDevAdd(bd,7,TRUE,TRUE)!=1) goto done;
  primary=Let2Drv('C',FALSE);
  if (primary && primary->bd==bd && primary->fs_type==FSt_REDSEA) {
    bd->flags&=~BDF_INITIALIZED;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=3) goto done;
    primary=Let2Drv('C',FALSE);
    first=Let2Drv('D',FALSE);
    last=Let2Drv('E',FALSE);
    if (primary && first && last && primary->bd==bd && first->bd==bd && last->bd==bd &&
        (bd->flags&BDF_READ_ONLY)==(flags&BDF_READ_ONLY) &&
        AtaPartitionPayload("C:/FRAG.BIN") && AtaPartitionPayload("D:/FRAG.BIN"))
      res|=32;
  }
  last=Let2Drv('E',FALSE);
  if (!last) goto done;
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
