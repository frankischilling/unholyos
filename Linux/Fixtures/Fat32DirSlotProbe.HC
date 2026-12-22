// Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC packs one to three
// records without splitting a name between two sectors.
I64 SlotRecord(CDrv *dv,U8 *buf,CDirEntry *de,U8 *name)
{
  Bool (*fill)(CFAT32DirEntry *,CDirEntry *,I64 *,CDate);
  I64 n=0;
  fill=&FAT32DirFill;
  MemSet(de,0,sizeof(CDirEntry));
  StrCpy(de->name,name);
  de->datetime=Str2Date("2/29/24");
  if (*name=='A') de->datetime=Str2Date("12/31/1979");
  if (*name=='L') de->datetime=Str2Date("1/1/2108");
  (*fill)(buf,de,&n,dv->fat32_local_time_offset);
  return n;
}

U0 SlotPad(U8 *buf,I64 count)
{
  I64 i;
  MemSet(buf,0,2*BLK_SIZE);
  for (i=0;i<count;i++) {
    MemCpy(buf+i*32,"SLOT TEST  ",11);
    buf[i*32+11]=RS_ATTR_VOL_ID;
  }
}

Bool SlotPlace(CDrv *dv,I64 c,U8 *dir,U8 *out,U8 *name,
               I64 start,I64 dest,I64 holes=0)
{
  CDirEntry de;
  U8 raw[96];
  I64 i,n=SlotRecord(dv,raw,&de,name);
  if (!(1<=n<=3)) return FALSE;
  SlotPad(dir,start);
  for (i=0;i<holes;i++) dir[(start+i)*32]=0xE5;
  // The next record must be cleared without clearing the rest of its sector.
  if (!holes) MemSet(dir+(dest+n)*32,0x5A,64);
  ClusWrite(dv,dir,c,1);
  if (DirNew(dv,"/SLOTS",&de,FALSE)) return FALSE;
  ClusRead(dv,out,c,1);
  if (!holes) {
    for (i=start;i<dest;i++) dir[i*32]=0xE5;
    MemSet(dir+(dest+n)*32,0,32);
  }
  MemCpy(dir+dest*32,raw,n*32);
  return !MemCmp(dir,out,2*BLK_SIZE);
}

I64 SlotAliases(CDrv *dv,I64 c,U8 *dir,U8 *out)
{
  CDirEntry de;
  I64 bits=0;
  SlotPad(dir,3);
  ClusWrite(dv,dir,c,1);
  SlotRecord(dv,dir+96,&de,"Case.TXT");
  DirNew(dv,"/SLOTS",&de,FALSE);
  SlotRecord(dv,dir+160,&de,"case.TXT");
  DirNew(dv,"/SLOTS",&de,FALSE);
  ClusRead(dv,out,c,1);
  if (!MemCmp(dir,out,2*BLK_SIZE)) bits|=1;
  if (FileFind("C:/SLOTS/Case.TXT") && FileFind("C:/SLOTS/case.TXT") &&
      !FileFind("C:/SLOTS/CASE.TXT")) bits|=2;
  return bits;
}

I64 SlotGrow(CDrv *dv,I64 c,U8 *dir,U8 *out)
{
  CDirEntry de;
  I64 bits=0,next;
  SlotPad(dir,30);
  ClusWrite(dv,dir,c,1);
  SlotRecord(dv,dir+30*32,&de,"Tail.TXT");
  DirNew(dv,"/SLOTS",&de,FALSE);
  next=ClusRead(dv,out,c,1);
  if (!MemCmp(dir,out,2*BLK_SIZE)) bits|=1;
  if (1<next<0x0FFFFFF8) {
    MemSet(dir,0,2*BLK_SIZE);
    if (ClusRead(dv,out,next,1)==INVALID_CLUS && !MemCmp(dir,out,2*BLK_SIZE))
      bits|=2;
  }
  return bits;
}

U0 Fat32DirSlotProbe()
{
  Bool (*mk)(CDrv *,U8 *,U8 *,I64);
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CDirEntry de;
  U8 *dir=MAlloc(2*BLK_SIZE),*out=MAlloc(2*BLK_SIZE);
  U8 *a="A.TXT",*b="Pair.TXT",*d="LongNameXX.ZZZ";
  U8 *old=DirCur;
  I64 bits=0,flags,c;
  mk=&FAT32MkDir;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->drv_offset!=2048 || dv->size!=132130 || FileFind("C:/SLOTS") ||
      !Cd("C:/")) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  if ((*mk)(dv,"/","SLOTS",0) && FileFind("C:/SLOTS",&de)) {
    c=de.clus;
    Free(de.full_name);
    if (SlotPlace(dv,c,dir,out,a,15,15)) bits|=1;
    if (SlotPlace(dv,c,dir,out,b,14,14)) bits|=2;
    if (SlotPlace(dv,c,dir,out,d,13,13)) bits|=4;
    if (SlotPlace(dv,c,dir,out,b,15,16)) bits|=8;
    if (SlotPlace(dv,c,dir,out,d,14,16)) bits|=16;
    if (SlotPlace(dv,c,dir,out,a,16,16)) bits|=32;
    if (SlotPlace(dv,c,dir,out,d,16,16)) bits|=64;
    if (SlotPlace(dv,c,dir,out,b,5,5,1)) bits|=128;
    if (SlotPlace(dv,c,dir,out,d,6,6,2)) bits|=256;
    if (SlotPlace(dv,c,dir,out,a,16,16,2)) bits|=512;
    if (SlotPlace(dv,c,dir,out,b,16,16,3)) bits|=1024;
    if (SlotPlace(dv,c,dir,out,b,14,14,2)) bits|=2048;
    bits|=SlotAliases(dv,c,dir,out)<<12;
    bits|=SlotGrow(dv,c,dir,out)<<14;
    Del("C:/SLOTS",,TRUE,FALSE);
  }
  dv->bd->flags=flags;
  Cd(old);
done:
  Free(old);
  Free(dir);
  Free(out);
  "FAT32 directory slots %X DONE\n",bits;
}
Fat32DirSlotProbe;
