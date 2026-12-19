// Terry A. Davis's DskCopy.HC, FileSysRedSea.HC and FileSysFAT.HC.
// The last deletion removes a directory containing a zero-length file.
I64 DirCopyRun(CDrv *dv)
{
  Bool (*copy)(U8 *,U8 *);
  CDirEntry de;
  CDate stamp=Str2Date("2/29/24");
  I64 bits=0,flags=dv->bd->flags,size,attr;
  U8 *old=DirCur,*stk=GetRSP,*buf=CAlloc(2*BLK_SIZE),*data;
  copy=&CopySingleZ;
  if (dv->fs_type==FSt_FAT32) {
    if (!Cd("C:/")) goto done;
  } else if (!Cd("B:/")) goto done;
  if (FileFind("CPYOPS")) goto done;
  dv->bd->flags&=~BDF_READ_ONLY;
  if (!DirMk("CPYOPS") || !Cd("CPYOPS")) goto done;
  MemSet(buf,'X',701);
  buf[700]='Y';
  if (FileWrite("SRC.BIN",buf,701,stamp) && (*copy)("SRC.BIN","ZIP.BIN.Z")) bits|=1;
  data=FileRead("ZIP.BIN.Z",&size,&attr);
  if (data && size==701 && !MemCmp(data,buf,701) && attr&RS_ATTR_COMPRESSED) bits|=2;
  Free(data);
  if ((*copy)("ZIP.BIN.Z","DST.BIN") && FileFind("DST.BIN",&de,FUF_JUST_FILES)) {
    if (de.datetime==stamp && de.size==701 && !(de.attr&RS_ATTR_COMPRESSED)) bits|=4;
    Free(de.full_name);
  }
  data=FileRead("DST.BIN",&size);
  if (data && size==701 && !MemCmp(data,buf,701)) bits|=8;
  Free(data);
  if (!CopySingle("DST.BIN","DST.BIN") && (*copy)("DST.BIN","DST.BIN")) bits|=16;
  if (!(*copy)("MISSING.BIN","NO.BIN") && !FileFind("NO.BIN")) bits|=32;
  if (Del("*",,FALSE,FALSE)==3 && FileWrite("EMPTY",buf,0) && FileFind("EMPTY"))
    bits|=64;
  if (Cd("..") && !Del("CPYOPS",,TRUE,FALSE) && !IsDir("CPYOPS") &&
        GetRSP==stk) bits|=128;
done:
  dv->bd->flags=flags;
  Cd(old);
  Free(old);
  Free(buf);
  return bits;
}

U0 DirCopyProbe()
{
  CDrv *c=Let2Drv('C',FALSE),*b=Let2Drv('B',FALSE);
  I64 fat=0,red=0;
  Bool old=Silent(TRUE);
  if (b && b->fs_type==FSt_REDSEA && b->bd->type==BDT_RAM)
    red=DirCopyRun(b);
  if (c && c->fs_type==FSt_FAT32 && c->spc==2 &&
        c->drv_offset==2048 && c->size==132130)
    fat=DirCopyRun(c);
  Silent(old);
  "Directory copies %X %X DONE\n",red,fat;
}

DirCopyProbe;
