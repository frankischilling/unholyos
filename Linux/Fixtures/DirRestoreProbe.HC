// Terry A. Davis's Kernel/BlkDev/DskDirContext.HC saves a drive pointer
// but restores it through Drv2Let, Drv and Cd.
U0 DirRestoreProbe()
{
  CDrv *boot=Let2Drv(':'),*ram,*copy=CAlloc(sizeof(CDrv));
  CBlkDev *bd;
  CDirContext *d;
  U8 *saved=DirCur,*mask="    ::/Home/*.HC;!Sub/Skip.HC        ",
     *path="    ::/Home/./././././././././.     ",*out;
  I64 bits=0;
  CDoc *doc=DocNew,*old_doc=Fs->put_doc;
  Bool raw=Raw(FALSE),silent=Silent(FALSE);
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=255;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  ram=Let2Drv('B');
  Cd("::/Home");
  Fs->put_doc=doc;
  d=DirContextNew(mask);
  if (d && !StrCmp(d->mask,"*.HC;!Sub/Skip.HC") &&
      MSize(d->mask)>=StrLen(mask)+2) bits|=1;
  DirContextDel(d);
  d=DirContextNew(path,,,TRUE);
  if (d && !*d->mask && MSize(d->mask)>=StrLen(path)+2 &&
      !StrCmp(Fs->cur_dir,"/Home")) bits|=2;
  DirContextDel(d);

  d=DirContextNew("B:/");
  Free(d->old_dir);
  d->old_dir=StrNew("Home/../Home");
  DirContextDel(d);
  if (Fs->cur_dv==boot && !StrCmp(Fs->cur_dir,"/Home")) bits|=4;
  Cd("::/Home");
  d=DirContextNew("B:/");
  Free(d->old_dir);
  d->old_dir=NULL;
  DirContextDel(d);
  if (Fs->cur_dv==ram && Fs->cur_dir && !StrCmp(Fs->cur_dir,"/")) bits|=8;
  Cd("::/Home");
  d=DirContextNew("B:/");
  MemCpy(copy,boot,sizeof(CDrv));
  d->old_dv=copy;
  DirContextDel(d);
  if (Fs->cur_dv==boot && !StrCmp(Fs->cur_dir,"/Home")) bits|=16;
  Fs->cur_dv=boot;

  d=DirContextNew("B:/");
  d->old_dv=copy;
  copy->dv_signature=0;
  try {
    DirContextDel(d);
  } catch {
    if (Fs->except_ch=='Drv' && Fs->cur_dv==ram) bits|=32;
    Fs->catch_except=TRUE;
    DirContextDel(d,FALSE);
  }
  Fs->cur_dv=boot;
  Cd("::/Home");
  d=DirContextNew("B:/");
  MemCpy(copy,boot,sizeof(CDrv));
  copy->drv_let='?';
  d->old_dv=copy;
  try {
    DirContextDel(d);
  } catch {
    if (Fs->except_ch=='Drv' && Fs->cur_dv==ram) bits|=64;
    Fs->catch_except=TRUE;
    DirContextDel(d,FALSE);
  }
  Fs->cur_dv=boot;
  Cd("::/Home");

  DocClear(doc,1);
  DrvEnable('B',FALSE);
  d=DirContextNew("B:/Test.DD");
  out=DocSave(doc);
  if (!d && Fs->cur_dv==boot && !StrCmp(Fs->cur_dir,"/Home") &&
      StrMatch("File System Not Supported",out)) bits|=128;
  Free(out);
  DirContextDel(d);
  Drv('B');
  d=DirContextNew("B:*.DD");
  if (d && d->dv==ram && !StrCmp(d->mask,"*.DD")) bits|=256;
  DirContextDel(d,FALSE);
  DrvEnable('B',TRUE);

  DirMk("B:/CtxGone");
  Cd("B:/CtxGone");
  d=DirContextNew("::/Home",,,TRUE);
  Del("B:/CtxGone",,TRUE,FALSE);
  DocClear(doc,1);
  DirContextDel(d);
  out=DocSave(doc);
  if (Fs->cur_dv==ram && !StrCmp(Fs->cur_dir,"/") &&
      StrMatch("File not found: \"CtxGone\".",out)) bits|=512;
  Free(out);
  Cd("::/");
  d=DirContextNew("::/Home",TRUE);
  if (d && !StrCmp(d->mask,"*") && !StrCmp(Fs->cur_dir,"/Home") &&
      !IsSilent) bits|=1024;
  DirContextDel(d);

  // An initializing device cannot be selected through Drv again.
  Cd("::/Home");
  d=DirContextNew("B:/");
  MemCpy(copy,boot,sizeof(CDrv));
  bd=CAlloc(sizeof(CBlkDev));
  bd->flags=BDF_INIT_IN_PROGRESS;
  copy->bd=bd;
  d->old_dv=copy;
  DirContextDel(d);
  if (Fs->cur_dv==copy && !StrCmp(Fs->cur_dir,"/")) bits|=2048;
  Fs->cur_dv=boot;
  Free(bd);

  // IsDir adds /* before the context splits the first pattern.
  Cd("::/Home");
  if (IsDir("B:/Missing.DD;!Other.DD") && !IsDir("B:/Missing.DD") &&
      !IsDir("B:/Absent/Name;*.HC") && !IsSilent &&
      Fs->cur_dv==boot && !StrCmp(Fs->cur_dir,"/Home")) bits|=4096;
  Fs->put_doc=old_doc;
  Cd(saved);
  Free(saved);
  Free(copy);
  DocDel(doc);
  Silent(silent);
  Raw(raw);
  "Dir restore %X\n",bits;
}

DirRestoreProbe;
