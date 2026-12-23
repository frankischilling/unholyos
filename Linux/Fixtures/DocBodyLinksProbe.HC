// Compare the indexed translation with the C++ adapter on the boot DVD.
Bool NativeLinkPair(U8 *name)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,HTG_SRC_SYM);
  U8 *save,*body=NULL,*adapter=NULL,*text,*needle;
  U8 *link=MStrPrint("MN:%s",name),*cpp=MStrPrint("MN:%sCpp",name);
  I64 kind,row=0,other=0;
  Bool ok=FALSE;

  if (sym) {
    save=sym->src_link;
    sym->src_link=NULL;
  }
  kind=EdLinkCvt(link,&body,,&row,EDF_BAIL);
  if (sym)
    sym->src_link=save;
  if (kind==LK_FILE_LINE && body && StrMatch(".UCPP",body) &&
      EdLinkCvt(cpp,&adapter,,&other,EDF_BAIL)==LK_FILE_LINE &&
      adapter && !StrCmp(body,adapter) && row!=other) {
    text=DocLineRead(body,row);
    needle=MStrPrint("%s(",name);
    if (text && StrMatch(needle,text))
      ok=TRUE;
    Free(text);
    Free(needle);
    text=DocLineRead(adapter,other);
    needle=MStrPrint("%sCpp(",name);
    if (!text || !StrMatch(needle,text))
      ok=FALSE;
    Free(text);
    Free(needle);
  }
  if (!ok)
    "Wrong body %s at %s,%d and %s,%d\n",name,body,row,adapter,other;
  Free(body);
  Free(adapter);
  Free(link);
  Free(cpp);
  return ok;
}

U0 DocBodyLinksProbe()
{
  I64 n=0;
  n+=NativeLinkPair("ClassRep2");
  n+=NativeLinkPair("DayOfWeek");
  n+=NativeLinkPair("DocInsDoc");
  n+=NativeLinkPair("DocPutS");
  n+=NativeLinkPair("DocRemSoftNewLines");
  n+=NativeLinkPair("DocRst");
  n+=NativeLinkPair("DocSave");
  n+=NativeLinkPair("DocUnlock");
  n+=NativeLinkPair("FileExtDot");
  n+=NativeLinkPair("FirstDayOfMon");
  n+=NativeLinkPair("FirstDayOfYear");
  n+=NativeLinkPair("FunSegFind");
  n+=NativeLinkPair("InstEntryFind");
  n+=NativeLinkPair("LastDayOfMon");
  n+=NativeLinkPair("LastDayOfYear");
  n+=NativeLinkPair("LexPutLine");
  n+=NativeLinkPair("MemberFind");
  n+=NativeLinkPair("QSort");
  n+=NativeLinkPair("QSort2a");
  n+=NativeLinkPair("QSort2b");
  n+=NativeLinkPair("YearStartDate");
  "Native link pairs %d DONE\n",n;
}
DocBodyLinksProbe;
