// Terry A. Davis's Adam/DolDoc/DocPopUp.HC and DocLink.HC both use
// FileNameAbs in Kernel/BlkDev/DskStrA.HC before dispatching a file.
Bool LaunchError(I64 op,Bool drive,CDoc *doc)
{
  CDrv *dv=Fs->cur_dv;
  CTask *popup=Fs;
  U8 *name="B:/Bad%s",*file=NULL,*needle=NULL;
  I64 num=42,error=0;
  try {
    if (drive)
      Fs->cur_dv=NULL;
    switch (op) {
      case 0: AdamFile(name,FALSE); break;
      case 1: PopUpFile(name,FALSE,Fs,&popup); break;
      case 2: PopUpRunFile(name,0,1,2); break;
      case 3: EdLinkCvt("FF:B:/Bad%s,Here:7",&file,&needle,&num); break;
      case 4: file=DocLinkFile("FL:B:/Bad%s,7"); break;
      case 5: DocLinkChk(doc,"FI:Test.DD"); break;
    }
  } catch {
    Fs->cur_dv=dv;
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  Free(file);
  Free(needle);
  return num==42 && popup==Fs && (drive && error=='Drv' || !drive && error=='StrPrint');
}

I64 LaunchLinks()
{
  CHashFun *fun=HashFind("LaunchError",Fs->hash_table,HTT_FUN);
  CDoc *doc=DocNew;
  U8 *old=fun->src_link,*file=NULL;
  I64 bits=0;
  Bool quiet=Silent(TRUE);
  fun->src_link="FI:B:/Bad%s";
  try {
    file=DocLinkFile("MN:LaunchError");
  } catch {
    if (Fs->except_ch=='StrPrint') bits|=1;
    Fs->catch_except=TRUE;
  }
  fun->src_link=old;
  Free(file);
  StrCpy(doc->filename.name,"?:/Missing.DD");
  try {
    DocLinkChk(doc,"FI:Test.DD");
  } catch {
    if (Fs->except_ch=='Drv') bits|=2;
    Fs->catch_except=TRUE;
  }
  StrCpy(doc->filename.name,"::/Missing108/File.DD");
  if (DocLinkChk(doc,"BF:Genesis,1:1"))
    bits|=4;
  doc->cur_entry=DocPrint(doc,"$$LK,\"Bad\",A=\"FI:B:/Bad%%s\"$$");
  try {
    DocPutKey(doc,0,SC_F5);
  } catch {
    if (Fs->except_ch=='StrPrint') bits|=8;
    if (doc->locked_flags&1 && doc->owning_task==Fs) bits|=16;
    Fs->catch_except=TRUE;
  }
  DocUnlock(doc);
  DocLock(doc);
  try {
    TermRightClickLink(doc,doc->cur_entry);
  } catch {
    if (Fs->except_ch=='StrPrint') bits|=32;
    if (doc->locked_flags&1 && doc->owning_task==Fs) bits|=64;
    Fs->catch_except=TRUE;
  }
  DocUnlock(doc);
  DocDel(doc);
  Silent(quiet);
  return bits;
}

U0 LaunchPathProbe()
{
  I64 i,bits=0,num=0;
  U8 *file=NULL,*needle=NULL;
  CDrv *dv=Fs->cur_dv;
  CDoc *doc=DocNew;
  StrCpy(doc->filename.name,"B:/Bad%s");
  for (i=0;i<6;i++) {
    if (LaunchError(i,FALSE,doc)) bits|=1<<i;
    if (LaunchError(i,TRUE,doc)) bits|=64<<i;
  }
  DocDel(doc);
  // DocLinkFile formats the result a second time during the parent search.
  if (EdLinkCvt("FF:B:/Bad%%s,Here:7",&file,&needle,&num)==LK_FILE_FIND &&
      file && !StrCmp(file,"B:/Bad%s") && needle && !StrCmp(needle,"Here") && num==7)
    bits|=4096;
  Free(file);
  Free(needle);
  file=NULL;
  try {
    file=DocLinkFile("FI:B:/Bad%%s");
  } catch {
    if (Fs->except_ch=='StrPrint')
      bits|=8192;
    Fs->catch_except=TRUE;
  }
  Free(file);
  file=NULL;
  try {
    Fs->cur_dv=NULL;
    if (EdLinkCvt("DN:Bad%s,8",&file,,&num)==LK_DEF &&
        file && !StrCmp(file,"Bad%s") && num==8)
      bits|=16384;
    Free(file);
    file=NULL;
    EdLinkCvt("BF:Genesis,1:1",&file);
  } catch {
    Fs->cur_dv=dv;
    if (Fs->except_ch=='Drv')
      bits|=32768;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  Free(file);
  "Launch path %X %X DONE\n",bits,LaunchLinks;
}
LaunchPathProbe;
