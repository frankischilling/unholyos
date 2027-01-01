// Terry A. Davis's Adam/DolDoc/DocLink.HC and Adam/Opt/Utils.
// Record the caller before each link operation releases its working strings.
CTask *ln_owner;
I64 ln_count,ln_pc[12][10];
U8 *ln_mem[12];

U0 LnTrace(U8 *p)
{
  I64 i,j;
  if (Fs!=ln_owner) return;
  j=ln_count++;
  if (j>=12) return;
  ln_mem[j]=p;
  for (i=0;i<10;i++) ln_pc[j][i]=Caller(i+1);
}

U0 LnAlloc(U8 *p) { LnTrace(p); }
U0 LnFree(U8 *p) { LnTrace(p); }

Bool LnPath(I64 j,U8 *expected)
{
  CHash *h;
  I64 i,off;
  U8 buf[160];
  if (j>=ln_count || j>=12) return FALSE;
  *buf=0;
  for (i=0;i<10;i++) {
    h=FunSegFind(ln_pc[j][i],&off);
    if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
    if (!StrCmp(h->str,"LnRun")) return !StrCmp(buf,expected);
    if (StrLen(buf)+StrLen(h->str)+2>sizeof(buf)) return FALSE;
    if (i) CatPrint(buf," ");
    CatPrint(buf,"%s",h->str);
  }
  return FALSE;
}

U0 LnTarget() {}

I64 LnRun()
{
  CHashFun *fun=HashFind("LnTarget",Fs->hash_table,HTT_FUN);
  CDoc *doc=DocNew("B:/LnCheck.DD");
  CDocEntry *e=DocPrint(doc,"$$LK,\"Target\",A=\"FI:B:/LnTarget.HC.Z\"$$");
  U8 *p,*q,*save=fun->src_link,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 n,r,flags=0,bits=0,sp=GetRSP;
  FileWrite("B:/LnTarget.HC.Z","here\nhere\n",10);
  fun->src_link="FF:B:/LnTarget.HC,here:2";
  ext[EXT_HEAPLOG_MALLOC]=&LnAlloc;
  ext[EXT_HEAPLOG_FREE]=&LnFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);

  ln_count=0;
  ln_owner=Fs;
  p=DocEntryLink(doc,e);
  ln_owner=NULL;
  if (ln_count==1 && p==ln_mem[0] && !StrCmp(p,e->aux_str) &&
      LnPath(0,"LnAlloc MAlloc StrNew DocEntryLink")) bits|=1;
  Free(p);

  ln_count=0;
  ln_owner=Fs;
  r=EdLinkCvt("DN:test,42",&p,&q,&n);
  ln_owner=NULL;
  if (r==LK_DEF && n==42 && !q && !StrCmp(p,"test") && ln_count==3 &&
      p==ln_mem[1] && ln_mem[0]==ln_mem[2] &&
      LnPath(0,"LnAlloc MAlloc StrNew EdLinkCvt") &&
      LnPath(2,"LnFree Free EdLinkCvt")) bits|=2;
  Free(p);

  ln_count=0;
  ln_owner=Fs;
  r=EdLinkCvt("AA:1,test",&p,&q,&n);
  ln_owner=NULL;
  if (r==LK_DOC_ANCHOR && !StrCmp(p,"1") && !StrCmp(q,"test") &&
      ln_count==4 && p==ln_mem[2] && q==ln_mem[1]) bits|=4;
  Free(p);
  Free(q);

  ln_count=0;
  ln_owner=Fs;
  r=EdLinkCvt("MN:LnTarget",&p,&q,&n);
  ln_owner=NULL;
  if (r==LK_FILE_FIND && n==2 && !StrCmp(p,"B:/LnTarget.HC.Z") &&
      !StrCmp(q,"here")) bits|=8;
  if (LnPath(1,"LnAlloc MAlloc StrNew EdLinkCvt EdLinkCvt") &&
      LnPath(3,"LnAlloc MAlloc StrNew MStrUtil FileNameAbs EdLinkCvt EdLinkCvt"))
    bits|=16;
  Free(p);
  Free(q);

  ln_count=0;
  ln_owner=Fs;
  p=DocLinkFile("MN:LnTarget");
  ln_owner=NULL;
  if (p && !StrCmp(p,"B:/LnTarget.HC.Z") &&
      LnPath(1,"LnAlloc MAlloc StrNew EdLinkCvt EdLinkCvt DocLinkFile") &&
      LnPath(3,"LnAlloc MAlloc StrNew MStrUtil FileNameAbs EdLinkCvt EdLinkCvt DocLinkFile"))
    bits|=32;
  Free(p);

  ln_count=0;
  ln_owner=Fs;
  p=DocLinkFile("DN:Name");
  ln_owner=NULL;
  if (!p && ln_count==5 && !ln_mem[3] && ln_mem[1]==ln_mem[4] &&
      LnPath(3,"LnFree Free EdLinkCvt DocLinkFile") &&
      LnPath(4,"LnFree Free DocLinkFile")) bits|=64;

  ln_count=0;
  ln_owner=Fs;
  r=DocLinkChk(doc,e->aux_str);
  ln_owner=NULL;
  if (r && LnPath(0,"LnAlloc MAlloc StrNew MStrUtil FileNameAbs DocLinkChk"))
    bits|=128;

  ln_count=0;
  ln_owner=Fs;
  r=DocOptEntry(doc,e,0);
  ln_owner=NULL;
  if (r==1 && !StrCmp(e->aux_str,"FI:B:/LnTarget.HC") &&
      LnPath(0,"LnAlloc MAlloc StrNew EdLinkCvt DocLinkFile DocOptEntry"))
    bits|=256;

  FlushMsgs(Fs);
  ln_count=0;
  ln_owner=Fs;
  r=LinkChkDoc(doc,&flags);
  ln_owner=NULL;
  // ScanKey can consume a queued message before the first link.
  n=0;
  while (n<ln_count && n<10 && LnPath(n,"LnFree Free JobDel ScanMsg ScanKey LinkChkDoc"))
    n++;
  if (!r && !flags && LnPath(n,"LnAlloc MAlloc StrNew DocEntryLink LinkChkDoc") &&
      LnPath(n+1,"LnAlloc MAlloc StrNew MStrUtil FileNameAbs DocLinkChk LinkChkDoc"))
    bits|=512;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  fun->src_link=save;
  if (sp==GetRSP && DocLock(doc)) {
    DocUnlock(doc);
    bits|=1024;
  }
  DocDel(doc);
  return bits;
}

"Link calls %X DONE\n",LnRun;
