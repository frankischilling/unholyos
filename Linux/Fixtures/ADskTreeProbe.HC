// Direct calls to Terry A. Davis's Adam/ABlkDev/ADskA.HC and ADskB.HC.
I64 ADskError(I64 which)
{
  I64 err=0,flags=FUF_EXPAND;
  Bool old_silent=Silent;
  CDirEntry de,*entry=NULL;
  MemSet(&de,0,sizeof(CDirEntry));
  de.full_name="?:/Bad.TXT.Z";
  StrCpy(de.name,"Bad.TXT.Z");
  de.size=512;
  try {
    switch (which) {
      case 0: TouchFile("?:/Bad.TXT","+?"); break;
      case 1: Size1(&de,&flags,0); break;
      case 2: Size1(&de,&flags,512); break;
      case 3: CopyTree("?:/Bad%d","?:/Out"); break;
      case 4: CopyTree("?:/In","?:/Bad%*s"); break;
      case 5: Copy("?:/In","?:/Out"); break;
      case 6: Move("?:/In","?:/Out"); break;
      case 7: CopyTree("?:/In","?:/Out"); break;
      case 8: DelTree("?:/In"); break;
      case 9: Touch("?:/In"); break;
      case 10: Size("?:/In"); break;
      case 11: FF("?:/In"); break;
      case 12: Zip("?:/In"); break;
      case 13: Unzip("?:/In"); break;
      case 14: LineRep("?:/In"); break;
      case 15: SizeRep("?:/In"); break;
      case 16: SizeRep1(&de,&flags); break;
      case 17:
        de.attr=RS_ATTR_DIR;
        CopyTree2(&de,2,2,"?:");
        break;
      case 18:
      case 19:
        entry=CAlloc(sizeof(CDirEntry));
        entry->full_name=StrNew(de.full_name);
        if (which==18) {
          entry->attr=RS_ATTR_DIR;
          DelTreeDirs(entry);
        } else
          DelTreeFiles(entry);
        entry=NULL;
        break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
    DirEntryDel(entry);
  }
  Silent(old_silent);
  return err;
}

I64 ADskTreeRAM()
{
  U8 letter=DrvNextFreeLet('A'),*save=DirCur,*src,*dst,*p;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  I64 bits=0,size=0;
  CDirEntry *tree,de;
  CDate stamp=Str2Date("04/08/2017 11:12:14");
  bd->max_blk=511;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1) {
    if (Drv(letter)) {
      if (DirMk("Src") && DirMk("Src/Sub") && DirMk("Dst") &&
            FileWrite("Src/Sub/A.TXT","ABC",3)) bits|=1;
      src=DirNameAbs("Src");
      dst=DirNameAbs("Dst");
      tree=FilesFind("Src/*",FUF_RECURSE);
      if (CopyTree2(tree,StrLen(src),StrLen(dst),dst)==3) bits|=2;
      DirTreeDel(tree);
      p=FileRead("Dst/Sub/A.TXT",&size);
      if (p && size==3 && !StrCmp(p,"ABC")) bits|=4;
      Free(p);
      p=FileNameAbs("Dst/Sub/A.TXT");
      TouchFile(p,"+H",stamp);
      if (FileFind(p,&de,FUF_JUST_FILES)) {
        if (de.attr&RS_ATTR_HIDDEN) bits|=8;
        if (de.datetime==stamp) bits|=16;
        Free(de.full_name);
      }
      TouchFile(p,"-H");
      if (FileFind(p,&de,FUF_JUST_FILES)) {
        if (!(de.attr&RS_ATTR_HIDDEN)) bits|=32;
        Free(de.full_name);
      }
      Free(p);
      if (DelTreeFiles(FilesFind("Dst/*",FUF_RECURSE))==1 &&
            IsDir("Dst/Sub") && !FileFind("Dst/Sub/A.TXT")) bits|=64;
      // Del with make_mask enters Sub and deletes its contents.
      if (!DelTreeDirs(FilesFind("Dst/*",FUF_RECURSE)) &&
            IsDir("Dst") && IsDir("Dst/Sub")) bits|=128;
      if (CopyTree(src,dst)==3 && FileFind("Dst/Sub/A.TXT")) bits|=256;
      if (!CopyTree(src,src) && !CopyTree(src,"Src/Child")) bits|=512;
      if (DelTreeDirs(FilesFind("Dst/*",FUF_RECURSE))==1 &&
            IsDir("Dst/Sub") && !FileFind("Dst/Sub/A.TXT")) bits|=1024;
      Free(src);
      Free(dst);
    }
    Cd(save);
    BlkDevDel(bd);
  }
  Free(save);
  return bits;
}

U0 ADskTreeProbe()
{
  I64 i,bits=0,res;
  if (CopyTree2(NULL,0,0,"")==1) bits|=1;
  if (!DelTreeDirs(NULL) && !DelTreeFiles(NULL)) bits|=2;
  for (i=0;i<3;i++)
    if (ADskError(i)=='Drv') bits|=4<<i;
  for (i=3;i<5;i++)
    if (ADskError(i)=='StrPrint') bits|=4<<i;
  for (i=5;i<20;i++)
    if (ADskError(i)=='Drv') bits|=4<<i;
  res=ADskTreeRAM;
  DocClear(,TRUE);
  "Adam tree %X %X DONE\n",bits,res;
}

ADskTreeProbe;
