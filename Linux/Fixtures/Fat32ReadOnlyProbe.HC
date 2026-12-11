Bool FatReadOnlyFile(U8 *name,U8 *bytes,I64 size,Bool readonly)
{
  CDirEntry de;
  U8 *data;
  I64 n;
  Bool okay=FALSE;
  if (FileFind(name,&de,FUF_JUST_FILES)) {
    data=FileRead(name,&n);
    okay=data && n==size && !MemCmp(data,bytes,size) &&
        !!(de.attr&RS_ATTR_READ_ONLY)==readonly;
    Free(data);
    Free(de.full_name);
  }
  return okay;
}

U0 Fat32ReadOnlyProbe()
{
  CBlkDev *bd=Let2BlkDev('C',FALSE);
  CFile *f;
  I64 flags,res=0;
  U8 *name="C:/RATTR.BIN",*a=CAlloc(BLK_SIZE),*b=CAlloc(BLK_SIZE);
  if (!bd) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    bd=Let2BlkDev('C',FALSE);
  }
  if (bd && a && b) {
    flags=bd->flags;
    bd->flags&=~BDF_READ_ONLY;
    MemSet(a,0x42,BLK_SIZE);
    MemSet(b,0x58,BLK_SIZE);
    if (FileWrite(name,a,BLK_SIZE,0,RS_ATTR_READ_ONLY) &&
        FatReadOnlyFile(name,a,BLK_SIZE,TRUE)) res|=1;
    if (FileWrite(name,b,BLK_SIZE) && FatReadOnlyFile(name,b,BLK_SIZE,FALSE)) res|=2;
    Touch(name,"+R");
    f=FOpen(name,"w+");
    if (f) {
      if (FBlkWrite(f,a,0,1)) res|=4;
      FClose(f);
    }
    if (FatReadOnlyFile(name,a,BLK_SIZE,TRUE)) res|=8;
    f=FOpen(name,"w",1);
    if (f) {
      if (FBlkWrite(f,b,0,1)) res|=16;
      FClose(f);
    }
    if (FatReadOnlyFile(name,b,BLK_SIZE,FALSE)) res|=32;
    Touch(name,"+R");
    if (Del(name,,,FALSE)==1 && !FileFind(name)) res|=64;
    bd->flags=flags;
  }
  Free(a);
  Free(b);
  "FAT32 readonly attr %02X\n",res;
}

Fat32ReadOnlyProbe;
