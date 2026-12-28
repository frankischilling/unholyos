// In Adam/DolDoc/DocLink.HC, DocFileEd closes the directory after the
// final action. A thrown action leaves that work to the outer handler.
I64 le_kind,le_entered,le_dir;

I64 LinkExitClick(CDoc *doc,CDocEntry *)
{
  le_entered=doc->owning_task==Fs && doc->filename.dirc &&
             !StrCmp(Fs->cur_dir,"/Doc");
  le_dir=doc->filename.dirc;
  if (le_kind==2)
    throw('LinkExit',TRUE);
  return 7;
}

I64 LinkExitCase(I64 kind)
{
  CDoc *doc=DocNew("T:/Doc/Exit.DD");
  U8 *addr=MStrPrint("%d",doc),*saved=DirCur,*after;
  I64 bits=0,n=1,old=Fs->border_src,err=0;
  Bool opened=FALSE;
  DocPrint(doc,"$$LK,\"Action\",A=\"FI:Target\"$$");
  DocTop(doc);
  doc->left_click_link=&LinkExitClick;
  le_kind=kind;
  le_entered=le_dir=0;
  if (kind==1)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  else
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  try {
    opened=DocFileEd(LK_DOC,addr,NULL,&n,DOF_DONT_WINMGR_SYNC);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  after=DirCur;
  if (Fs->border_src==old && n==1) bits|=1;
  if ((kind!=1)==le_entered) bits|=2;
  if (doc->filename.dirc && (kind==1 || le_dir==doc->filename.dirc))
    bits|=4;
  if (kind==2) {
    if (err=='LinkExit' && !opened) bits|=8;
    if (doc->owning_task==Fs && doc->cur_entry==doc) bits|=16;
    if (!StrCmp(Fs->cur_dir,"/Doc")) bits|=32;
    if (err=='LinkExit' && doc->filename.dirc && StrCmp(saved,after) &&
        !StrCmp(Fs->cur_dir,"/Doc"))
      DirContextDel(doc->filename.dirc);
  } else {
    if (!err && opened) bits|=8;
    if (!doc->owning_task) bits|=16;
    if (!StrCmp(saved,after)) bits|=32;
  }
  doc->filename.dirc=NULL;
  DocUnlock(doc);
  DocDel(doc);
  Cd(saved);
  Free(after);
  Free(saved);
  Free(addr);
  return bits;
}

U0 LinkExitProbe()
{
  I64 a=LinkExitCase(0),b=LinkExitCase(1),c=LinkExitCase(2);
  "Link exit %X %X %X DONE\n",a,b,c;
}
LinkExitProbe;
