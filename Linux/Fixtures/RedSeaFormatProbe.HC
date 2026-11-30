Bool RedSeaFormatFill(U8 *buf,I64 value)
{
  I64 i;
  for (i=0;i<BLK_SIZE;i++)
    if (buf[i]!=value) return FALSE;
  return TRUE;
}

U0 RedSeaFormatProbe()
{
  CDrv *dv,*selected=NULL;
  CBlkDev *bd;
  U8 *buf,*saved_dir;
  I64 let,flags,old_root,res=0,root,bitmap,sects,tail,roots=3,tail_value=0;
  Bool reboot,quick;
  for (let='C';let<='L';let++)
    if ((dv=Let2Drv(let,FALSE)) && dv->bd->type==BDT_ATA &&
        (dv->drv_offset==2048 || dv->drv_offset==134241))
      if (!selected || dv->drv_offset>selected->drv_offset)
        selected=dv;
  if (!selected) {
    "RedSea no ATA partition\n";
    return;
  }
  dv=selected;
  let=Drv2Let(dv);
  bd=dv->bd;
  flags=bd->flags;
  old_root=bd->init_root_dir_blks;
  quick=dv->drv_offset==2048;
  sects=dv->size;
  if (quick) {
    sects=132132;
    roots=1;
    tail_value=0xA5;
  }
  reboot=dv->fs_type==FSt_REDSEA;
  tail=dv->drv_offset+sects-1;
  bitmap=(sects+4095)/4096;
  root=dv->drv_offset+bitmap+1;
  buf=MAlloc(BLK_SIZE);
  saved_dir=DirCur;
  if (!reboot) {
    bd->flags&=~BDF_READ_ONLY;
    bd->init_root_dir_blks=roots;
    Fmt(let,quick,FALSE,FSt_REDSEA);
  }
  if (dv->fs_type==FSt_REDSEA && BlkRead(dv,buf,dv->drv_offset,1) &&
      buf[3]==0x88 && buf[510]==0x55 && buf[511]==0xAA) res|=1;
  if (dv->spc==1 && dv->size==sects && dv->root_clus==root && dv->data_area==root-1 &&
      dv->fat1==dv->drv_offset+1 && dv->fat1==dv->fat2) res|=2;
  if (BlkRead(dv,buf,dv->fat1,1) && buf[0]==(1<<(roots+1))-1) res|=4;
  if (BlkRead(dv,buf,tail,1) && RedSeaFormatFill(buf,tail_value)) res|=8;
  if (BlkRead(dv,buf,root,1) && buf[2]=='.' &&
      buf[66]=='.' && buf[67]=='.' && buf(I64 *)[6]==roots*BLK_SIZE) res|=16;
  if (reboot && quick) {
    bd->flags&=~BDF_READ_ONLY;
    Fmt(let,TRUE,FALSE,FSt_FAT32);
    if (dv->fs_type==FSt_FAT32 && dv->spc==1 && dv->root_clus==2 &&
        BlkRead(dv,buf,tail,1) && RedSeaFormatFill(buf,0xA5)) res|=32;
  }
  bd->flags=flags;
  bd->init_root_dir_blks=old_root;
  if (saved_dir) {
    Cd(saved_dir);
    Free(saved_dir);
  }
  Free(buf);
  "RedSea %d %d %02X\n",quick,reboot,res;
}
RedSeaFormatProbe;
