// Terry A. Davis's FileSysRedSea.HC formats full_name before matching.
I64 PathSearchError(U8 *name,I64 flags)
{
  I64 code=0;
  try {
    if (flags<0)
      Cd(name,TRUE);
    else if (flags)
      DirTreeDel(FilesFind(name,flags));
    else
      DirMk(name);
  } catch {
    code=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (code=='StrPrint' && !StrCmp(Fs->cur_dir,"/PTest"))
    return 1;
  return 0;
}

U0 PathSearchProbe()
{
  I64 letter=DrvNextFreeLet('A');
  U8 *save=DirCur,*buf=CAlloc(BLK_SIZE);
  U8 *pct=MStrPrint("%C:/PTest/Pct%%.TXT",letter);
  U8 *thing=MStrPrint("%C:/PTest/Thing.TXT",letter);
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDirEntry *e,*head;
  I64 bits=0;
  I64 (*write)(CDrv *dv,U8 *dir,U8 *name,U8 *buf,I64 size,CDate cdt,I64 attr);
  write=&RedSeaFileWrite;
  bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1) {
    if (Drv(letter) && DirMk("PTest") && Cd("PTest")) {
      FileWrite("Pct%%.TXT","123",3);
      FileWrite("Thing%Y.TXT","123",3);
      head=FilesFind("*",FUF_JUST_FILES);
      for (e=head;e;e=e->next) {
        if (!StrCmp(e->name,"Pct%%.TXT") && !StrCmp(e->full_name,pct) &&
              MSize(e->full_name)==24) bits|=1;
        if (!StrCmp(e->name,"Thing%Y.TXT") && !StrCmp(e->full_name,thing)) bits|=2;
      }
      DirTreeDel(head);
      head=FilesFind("Thing.TXT",FUF_JUST_FILES);
      if (head && !head->next && !StrCmp(head->name,"Thing%Y.TXT")) bits|=4;
      DirTreeDel(head);
      Cd("/");
      head=FilesFind("Thing.TXT",FUF_RECURSE|FUF_JUST_FILES);
      if (head && !head->next && !StrCmp(head->full_name,thing)) bits|=8;
      DirTreeDel(head);
      if (PathSearchError("/PTest/Bad%p",0)) bits|=16;
      if (!FileFind("/PTest/Bad%p")) bits|=32;
      Cd("/");
      if (PathSearchError("/PTest/Sub%p",-1)) bits|=256;
      if (!FileFind("/PTest/Sub%p")) bits|=512;
      // Bypass FileWrite's own FileNameAbs to plant a malformed leaf.
      (*write)(Let2Drv(letter),"/PTest","Bad%p.TXT",buf,3,Now,0);
      Cd("/");
      if (PathSearchError("/PTest/*",FUF_JUST_FILES)) bits|=64;
      Cd("/");
      if (PathSearchError("/PTest/*",FUF_JUST_DIRS)) bits|=128;
      Cd("/");
      if (PathSearchError("/*",FUF_RECURSE|FUF_JUST_FILES)) bits|=1024;
    }
    Cd(save);
    BlkDevDel(bd);
  }
  Free(buf);
  Free(thing);
  Free(pct);
  Free(save);
  "Path search %X DONE\n",bits;
}
PathSearchProbe;
