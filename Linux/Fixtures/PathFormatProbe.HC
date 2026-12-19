// Terry A. Davis's Kernel/BlkDev/DskStrA.HC calls Drv2Let and CatPrint.
Bool PathResult(U8 *s,U8 *expected)
{
  Bool ok=s && !StrCmp(s,expected);
  Free(s);
  return ok;
}

I64 PathFailure(I64 which)
{
  CDrv *dv=Fs->cur_dv;
  U8 *p=NULL;
  I64 error=0;
  try {
    if (which<3) Fs->cur_dv=NULL;
    switch (which) {
      case 0: p=DirNameAbs("X:/Folder"); break;
      case 1: p=FileNameAbs("X:/File.HC"); break;
      case 2: p=DirFile("::/Kernel"); break;
      case 3: p=DirNameAbs("X:/Folder%d"); break;
      case 4: p=FileNameAbs("X:/Leaf%s.HC"); break;
      case 5: p=FileNameAbs("X:/A%*/B.HC"); break;
      case 6: p=FileNameAbs("X:/File.HC",FUF_RECURSE); break;
      case 7: p=FileRead("?:/Read%u.HC"); break;
      case 8: FileWrite("?:/Write%X.HC","",0); break;
      case 9: FClose(FOpen("?:/Open%04d.HC","r")); break;
      case 10: CopySingle("?:/From.HC","?:/To%z.HC"); break;
      case 11: HomeSet("?:/Home%h*X"); break;
      case 12: p=DirFile("?:/Dir%s"); break;
      case 13: PutFileLink("?:/Link%S.HC"); break;
      case 14: PutDirLink("?:/Link%p"); break;
    }
  } catch {
    Fs->cur_dv=dv;
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  Free(p);
  return error;
}

I64 PathRamProbe()
{
  U8 letter=DrvNextFreeLet('A'),*save=DirCur,*p;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  I64 bits=0,size=0;
  CFile *f;
  bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1) {
    if (Drv(letter)) {
      if (DirMk("Fmt%%Dir") && Cd("Fmt%%Dir") &&
            !StrCmp(Fs->cur_dir,"/Fmt%Dir")) bits|=1;
      Cd("/");
      if (FileWrite("Pct%%.TXT","ABC",3) && FileFind("Pct%%.TXT") &&
            !FileFind("Pct%.TXT")) bits|=2;
      p=FileRead("Pct%%%%.TXT",&size);
      if (p && size==3 && !StrCmp(p,"ABC")) bits|=4;
      Free(p);
      f=FOpen("Pct%%%%.TXT","r");
      if (f && FSize(f)==3) bits|=8;
      FClose(f);
    }
    Cd(save);
    BlkDevDel(bd);
  }
  Free(save);
  return bits;
}

U0 PathFormatProbe()
{
  I64 bits=0,i;
  Bool raw;
  U8 *dir,*s;
  CDrv *dv=Fs->cur_dv;
  if (PathResult(DirNameAbs("X:/One%%two/%%/a%Yb"),"X:/One%two/%/ab")) bits|=1;
  if (PathResult(FileNameAbs("x:/A%%B/name%%.HC"),"x:/A%B/name%.HC")) bits|=2;
  if (PathResult(FileNameAbs("X:/A/../%%/./file%Y.txt"),"X:/%/file.txt")) bits|=4;
  if (PathResult(DirNameAbs("X:/%04%/abc%Y"),"X:/%/abc")) bits|=8;
  if (PathResult(FileNameAbs("X:/A//B//Name.HC"),"X:/B/Name.HC")) bits|=16;
  if (PathResult(DirNameAbs("X:/A//B/../../C"),"X:/C")) bits|=32;
  for (i=0;i<3;i++)
    if (PathFailure(i)=='Drv') bits|=64<<i;
  for (i=3;i<6;i++)
    if (PathFailure(i)=='StrPrint') bits|=64<<i;
  if (PathFailure(6)=='FUF') bits|=4096;
  for (i=7;i<=12;i++)
    if (PathFailure(i)=='StrPrint') bits|=128<<i;
  dir=Fs->cur_dir;
  Fs->cur_dir=NULL;
  Fs->cur_dv=NULL;
  s=DirNameAbs(" X:/%%/.. ");
  Fs->cur_dv=dv;
  Fs->cur_dir=dir;
  if (PathResult(s," X:/%%/.. ")) bits|=8192;
  bits|=PathRamProbe<<20;
  raw=Raw(FALSE);
  if (PathFailure(13)=='StrPrint') bits|=1<<24;
  if (PathFailure(14)=='StrPrint') bits|=1<<25;
  Raw(raw);
  "Path format %X DONE\n",bits;
}

PathFormatProbe;
