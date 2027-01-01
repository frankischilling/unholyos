// Read the native body and its C++ adapter or HolyC assembly entry from disk.
Bool NativeLinkPair(U8 *name,Bool assembly=FALSE)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,HTG_SRC_SYM);
  U8 *save,*body=NULL,*adapter=NULL,*text,*needle;
  U8 *link=MStrPrint("MN:%s",name),*entry;
  I64 kind,row=0,other=0;
  Bool ok=FALSE;

  if (assembly)
    entry=MStrPrint("MN:%sHC",name);
  else
    entry=MStrPrint("MN:%sCpp",name);
  if (sym) {
    save=sym->src_link;
    sym->src_link=NULL;
  }
  kind=EdLinkCvt(link,&body,,&row,EDF_BAIL);
  if (sym)
    sym->src_link=save;
  if (kind==LK_FILE_LINE && body && StrMatch(".UCPP",body) &&
      EdLinkCvt(entry,&adapter,,&other,EDF_BAIL)==LK_FILE_LINE && adapter &&
      (assembly && StrMatch("Kernel/QSort.asm",adapter) ||
       !assembly && !StrCmp(body,adapter) && row!=other)) {
    text=DocLineRead(body,row);
    needle=MStrPrint("%s(",name);
    if (text && StrMatch(needle,text))
      ok=TRUE;
    Free(text);
    Free(needle);
    text=DocLineRead(adapter,other);
    if (assembly)
      needle=MStrPrint("%sHC:",name);
    else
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
  Free(entry);
  return ok;
}

U0 NativeEntryLink(U8 *name,U8 *callee)
{
  CHashFun *sym=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *save,*body=NULL,*entry=NULL;
  I64 row=0,other=0;
  U8 *link,*target;
  if (!sym) {
    "%s entry 0\n",name;
    return;
  }
  link=MStrPrint("MN:%s",name);
  target=MStrPrint("MN:%s",callee);
  save=sym->src_link;
  sym->src_link=NULL;
  EdLinkCvt(link,&body,,&row);
  sym->src_link=save;
  EdLinkCvt(target,&entry,,&other);
  "%s entry %d\n",name,other>0 && row==other && body && entry && !StrCmp(body,entry);
  Free(body);
  Free(entry);
  Free(link);
  Free(target);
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
  n+=NativeLinkPair("QSort",TRUE);
  n+=NativeLinkPair("QSort2a",TRUE);
  n+=NativeLinkPair("QSort2b",TRUE);
  n+=NativeLinkPair("YearStartDate");
  "Native link pairs %d DONE\n",n;
  "Doc body links %d\n",NativeLinkPair("DocRead")+NativeLinkPair("DocTop")+
        NativeLinkPair("DocBottom")+NativeLinkPair("Doc2PlainText");
}
DocBodyLinksProbe;
