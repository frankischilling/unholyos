// Only on a private snapshot of MakeFAT32's writable test image.
// Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC::FAT32Fmt.
U0 FormatEntryProbe()
{
  CDrv *c=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U0 (*fmt)(U8,Bool);
  I64 bits=0,flags;
  U8 buf[BLK_SIZE],mirror[BLK_SIZE],*stk=GetRSP;
  U32 *fat=buf;
  fmt=&FAT32Fmt;
  if (!c) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    c=Let2Drv('C',FALSE);
  }
  if (!c || c->fs_type!=FSt_FAT32 || c->spc!=2 || c->root_clus!=2 ||
      c->drv_offset!=2048 || c->size!=132130 || !FileFind("C:/FRAG.BIN") ||
      !FileFind("C:/LongNameExample.txt")) goto done;
  flags=c->bd->flags;
  c->bd->flags&=~BDF_READ_ONLY;
  (*fmt)('C',TRUE);
  if (!c->owning_task && !c->bd->owning_task && stk==GetRSP) bits|=1;
  if (c->fs_type==FSt_FAT32 && c->spc==1 && c->root_clus==2 &&
      c->fat1==2080 && c->fat2==3113 && c->data_area==4144) bits|=2;
  if (BlkRead(c,buf,c->fat1,1) && BlkRead(c,mirror,c->fat2,1) &&
      !MemCmp(buf,mirror,BLK_SIZE) && !fat[0] && fat[1]==0x0FFFFFFF &&
      fat[2]==0x0FFFFFFF && !fat[3]) bits|=4;
  if (c->fis && c->fis->most_recently_alloced==2 &&
      !FileFind("C:/FRAG.BIN")) bits|=8;
  c->bd->flags=flags;
done:
  "Format entry %X DONE\n",bits;
}

FormatEntryProbe;
