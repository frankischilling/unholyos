// The last name in a four-caller PrintErr line distinguishes the operation
// from the helper that enters or restores a directory in DskDirContext.HC.
CTask *dir_call_owner;
U8 dir_call_text[512];
I64 dir_call_count;

Bool DirCallText(U8 *s)
{
  if (Fs!=dir_call_owner) return FALSE;
  if (StrMatch("ERROR:",s)) {
    dir_call_count++;
    if (StrLen(dir_call_text)+StrLen(s)<sizeof(dir_call_text))
      StrCpy(dir_call_text+StrLen(dir_call_text),s);
  }
  return TRUE;
}

Bool DirCallMatch(U8 *fs,U8 *operation,U8 *name,U8 *expected_dir,
                  Bool restore=FALSE,Bool removed=FALSE)
{
  U8 *msg,*before,*cwd=DirCur,*tag="$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ ";
  U8 *action="New";
  Bool ok;
  if (restore) action="Del";
  if (removed)
    before=MStrPrint("%s &Cd &DirContextNew &Del %sFile not found: \"%s\".\n",
                     fs,tag,name);
  else
    before=StrNew("");
  msg=MStrPrint("%s%s &Cd &DirContext%s &%s %sFile not found: \"%s\".\n",
                before,fs,action,operation,tag,name);
  ok=!StrCmp(dir_call_text,msg) && !StrCmp(cwd,expected_dir);
  Free(before);Free(msg);Free(cwd);
  *dir_call_text=0;
  return ok;
}

I64 DirCallCases(U8 *fs)
{
  I64 bits=0,exc=0;
  U8 *root=DirCur,*buf=CAlloc(BLK_SIZE);
  CDirContext *ctx;
  CFile *f;
  CDoc *doc;

  *dir_call_text=0;
  dir_call_count=0;
  StrCpy(buf,"test");
  if (DirMk("Sub") && FileWrite("Sub/C.TXT",buf,4) && Cd("Sub") &&
      DelTree("../Sub")==1 && DirCallMatch(fs,"Del","Sub",root,TRUE))
    bits|=1;
  Cd(root);
  if (!Del("Missing/Test") && DirCallMatch(fs,"Del","Missing",root))
    bits|=2;
  if (!FilesFind("NoFind/*") && DirCallMatch(fs,"FilesFind","NoFind",root))
    bits|=4;
  if (!CopyTree("NoCopy/Sub","Dst") && DirCallMatch(fs,"CopyTree","NoCopy",root))
    bits|=8;
  if (!DirMk("NoMk/Sub") && DirCallMatch(fs,"DirMk","NoMk",root))
    bits|=16;
  if (!FOpen("NoOpen/Check","w") && DirCallMatch(fs,"FOpen","NoOpen",root,FALSE,TRUE))
    bits|=32;

  if (DirMk("Close") && (f=FOpen("Close/Check","w"))) {
    DelTree("Close");
    try FClose(f);
    catch {
      exc=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (exc=='File' && DirCallMatch(fs,"FClose","Close",root))
      bits|=64;
    if (exc=='File' && DirMk("Close")) {
      FClose(f);
      if (FileFind("Close/Check")) bits|=128;
    }
  }
  doc=DocNew("NoLink/Test.DD");
  if (!DocLinkChk(doc,"FL:Missing.TXT,1") && DirCallMatch(fs,"DocLinkChk","NoLink",root))
    bits|=256;
  DocDel(doc);
  if (DirMk("Ctx") && Cd("Ctx") && (ctx=DirContextNew("../*"))) {
    DelTree("Ctx");
    DirContextDel(ctx);
    if (DirCallMatch(fs,"DirCallCases","Ctx",root,TRUE)) bits|=512;
  }
  if (dir_call_count==10) bits|=1024;
  Cd(root);
  Free(root);
  Free(buf);
  return bits;
}

U0 DirectoryCallers()
{
  I64 red=0,fat=0,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CKeyDevEntry *hook;
  Bool raw;
  U8 *saved=DirCur,*ram;
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) &&
      Fs->cur_dv->bd==bd && bd->type==BDT_RAM) {
    raw=Raw(ON);
    dir_call_owner=Fs;
    hook=KeyDevAdd(NULL,&DirCallText,0x20000000);
    try {
      if (DirMk("Caller") && Cd("Caller"))
        red=DirCallCases("RedSeaCd");
      Cd("/");
      (*fmt)(letter,TRUE);
      if (Fs->cur_dv->fs_type==FSt_FAT32 && DirMk("Caller") && Cd("Caller"))
        fat=DirCallCases("FAT32Cd");
    } catch
      Fs->catch_except=TRUE;
    KeyDevRem(hook);
    dir_call_owner=NULL;
    Raw(raw);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  "Directory callers %X %X DONE\n",red,fat;
}

DirectoryCallers;
