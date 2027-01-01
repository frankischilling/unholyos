I64 path_errors,path_callers,path_frames;

Bool PathLookupSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

Bool PathLookupCalls(I64 which)
{
  U8 **p=Fs->except_callers;
  static U8 *outer[15]={"","FileNameAbs","DirFile","","","FileNameAbs","",
      "FileRead","FileWrite","FOpen","CopySingle","HomeSet","DirFile",
      "PutFileLink","PutDirLink"};
  if (which<3) {
    if (!PathLookupSite(*p++,"DrvChk") || !PathLookupSite(*p++,"Drv2Let")) return FALSE;
  } else if (which==6) {
    if (!PathLookupSite(*p++,"FileFind")) return FALSE;
  } else if (!PathLookupSite(*p++,"StrPrintJoin") || !PathLookupSite(*p++,"CatPrint"))
    return FALSE;
  if (which<4 || which==5 || which==11 || which==12 || which==14) {
    if (!PathLookupSite(*p++,"DirNameAbs")) return FALSE;
  } else if (!PathLookupSite(*p++,"FileNameAbs")) return FALSE;
  if (*outer[which] && !PathLookupSite(*p++,outer[which])) return FALSE;
  return PathLookupSite(*p++,"PathLookupTrace") && PathLookupSite(*p,"PathLookup");
}

Bool PathLookupStack(I64 which)
{
  I64 i,*bp=Fs->except_rbp;
  for (i=0;i<TASK_EXCEPT_CALLERS-1;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (PathLookupSite(bp[1],"PathLookupTrace")) {
      bp=*bp;
      return bp && ChkPtr(bp) && bp[2]==which && bp[1]==Fs->except_callers[i+1];
    }
    bp=*bp;
  }
  return FALSE;
}

U0 PathLookupTrace(I64 which)
{
  CDrv *dv=Fs->cur_dv;
  U8 *p=NULL;
  I64 error='StrPrint';
  if (which<3) error='Drv';
  if (which==6) error='FUF';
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
    Fs->catch_except=TRUE;
    if (Fs->except_ch==error) Bts(&path_errors,which);
    if (PathLookupCalls(which)) Bts(&path_callers,which);
    if (PathLookupStack(which)) Bts(&path_frames,which);
  }
  Fs->cur_dv=dv;
  Free(p);
}

U8 *PathNameSelect(I64 m)
{
  switch (m) {
    case 0:return DirFile("One/Two/Bad.TXT");
    case 1:return DirFile("One/Two","Pick","TXT");
    case 2:return DirFile("One/Two",NULL,"HC");
    case 3:return DirFile("One/Two","Missing",".TXT");
    case 4:return DirFile("One/Two",NULL,".PRJ.Z");
    case 5:return FileNameAbs("One/Two/Pick.TXT",FUF_SCAN_PARENTS);
    case 6:return FileNameAbs("One/Two/Pick.TXT",FUF_SCAN_PARENTS|FUF_Z_OR_NOT_Z);
    case 7:return FileNameAbs("One/Two/Pick.TXT",FUF_Z_OR_NOT_Z);
    case 8:return FileNameAbs("One/Two/Never.TXT",FUF_SCAN_PARENTS|FUF_Z_OR_NOT_Z);
    case 9:return DirFile("One/Two","");
  }
  return NULL;
}

I64 PathLookupCases(I64 letter)
{
  static U8 *names[10]={"/One/Two","/One/Pick.TXT","/One/One.HC",
      "/One/Two/Missing.TXT","/One/Two/Two.PRJ.Z","/One/Pick.TXT",
      "/One/Two/Pick.TXT.Z","/One/Two/Pick.TXT.Z","/One/Two/Never.TXT","/One/Two/"};
  I64 m,bits=0,b;
  U8 *p;
  DirMk("One");
  DirMk("One/Two");
  FileWrite("One/Pick.TXT","A",1);
  FileWrite("One/Two/Pick.TXT.Z","Z",1);
  FileWrite("One/One.HC","H",1);
  for (m=0;m<10;m++) {
    p=PathNameSelect(m);
    if (p && *p==letter && p[1]==':' && !StrCmp(p+2,names[m]) &&
        !StrCmp(Fs->cur_dir,"/") && Drv2Let==letter) bits|=1<<m;
    Free(p);
  }
  // DskStrA.HC keeps the first failed candidate on a parent hit,
  // and both failed candidates when it returns the default copy.
  b=Fs->data_heap->used_u8s;
  Free(PathNameSelect(1));
  if (Fs->data_heap->used_u8s-b==24+offset(CMemUsed.start)) bits|=1024;
  b=Fs->data_heap->used_u8s;
  Free(PathNameSelect(3));
  if (Fs->data_heap->used_u8s-b==2*(24+offset(CMemUsed.start))) bits|=2048;
  return bits;
}

U0 PathLookup()
{
  I64 i,letter=DrvNextFreeLet('A'),red=0,fat=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *saved=DirCur,*ram;
  U0 (*fmt)(U8,Bool);
  Bool raw=Raw(FALSE);
  path_errors=path_callers=path_frames=0;
  for (i=0;i<15;i++) PathLookupTrace(i);
  Raw(raw);
  fmt=&FAT32Fmt;
  bd->max_blk=2047;
  bd->RAM_dsk=ram=CAlloc(2048*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) && Fs->cur_dv->bd==bd) {
    red=PathLookupCases(letter);
    (*fmt)(letter,TRUE);
    if (Fs->cur_dv->fs_type==FSt_FAT32) fat=PathLookupCases(letter);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  "Path lookup %X %X %X %X %X DONE\n",path_errors,path_callers,path_frames,red,fat;
}
PathLookup;
