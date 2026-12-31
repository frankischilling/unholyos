// Compare the help editor and index calls in Terry A. Davis's Adam/AHash.HC.
CTask *ahf_owner;
I64 ahf_n,ahf_size[64],ahf_pc[64][4];
U8 *ahf_ptr[64],*ahf_sep;
Bool ahf_split;

U0 AhfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==ahf_owner && ahf_n<64) {
    j=ahf_n++;
    bp=*bp;
    ahf_ptr[j]=p;
    ahf_size[j]=bp[2];
    if (ahf_sep) ahf_split=!*ahf_sep;
    for (i=0;i<4;i++) ahf_pc[j][i]=Caller(i+1);
  }
}

U0 AhfFree(U8 *p)
{
  I64 i,j;
  if (Fs==ahf_owner && ahf_n<64) {
    j=ahf_n++;
    ahf_ptr[j]=p;
    ahf_size[j]=-1;
    for (i=0;i<4;i++) ahf_pc[j][i]=Caller(i+1);
  }
}

Bool AhfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(ahf_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool AhfPair(I64 a,I64 b)
{
  return ahf_ptr[a]==ahf_ptr[b] && ahf_size[b]==-1 && AhfSite(b,0,"Free");
}

Bool AhfWho(Bool map)
{
  CHashTable *table=HashTableNew(1);
  CHashGeneric x,y;
  CDoc *doc=DocNew;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*b=ext[EXT_HEAPLOG_FREE],*s,*first,*second;
  I64 sp=GetRSP;
  Bool ok=FALSE;
  MemSet(&x,0,sizeof(CHashGeneric));
  MemSet(&y,0,sizeof(CHashGeneric));
  x.type=y.type=HTT_FRAME_PTR;
  x.str="Apple";
  x.user_data0=47;
  y.str="Bee";
  y.user_data0=5;
  x.next=&y;
  table->body[0]=&x;
  ahf_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ahf_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&AhfAlloc;
    ext[EXT_HEAPLOG_FREE]=&AhfFree;
    try {
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      if (map) Who("+m-r",table,,doc);
      else Who("-r",table,,doc);
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      ok=TRUE;
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      Fs->catch_except=TRUE;
    }
    ext[EXT_HEAPLOG_MALLOC]=a;
    ext[EXT_HEAPLOG_FREE]=b;
    ahf_owner=NULL;
  }
  POPFD
  s=DocSave(doc);
  first=StrMatch("Apple",s);
  second=StrMatch("Bee",s);
  ok=ok && sp==GetRSP && first && second && (first>second)==map &&
     ahf_n==53 && ahf_size[5]==32 && AhfPair(5,32) &&
     ahf_size[6]==32 && AhfPair(6,7) && AhfSite(6,1,"QSort") &&
     AhfSite(6,2,"Who") && AhfSite(7,1,"QSort") && AhfSite(7,2,"Who") &&
     AhfSite(8,2,"DocPrint") && AhfSite(8,3,"Who") && AhfPair(0,52);
  Free(s);
  table->body[0]=NULL;
  HashTableDel(table);
  DocDel(doc);
  return ok;
}

U0 HelpFrames()
{
  CTask *t=CAlloc(sizeof(CTask));
  CDoc *doc=DocNew;
  CHashFun f;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*b=ext[EXT_HEAPLOG_FREE];
  U8 *text=NULL,*section=NULL,*input=StrNew("XYZ;Kernel/One;Kernel/Two;"),*cursor=input;
  I64 i,prev=9,sp=GetRSP,bits=0;
  MemSet(&f,0,sizeof(CHashFun));
  f.type=HTT_FUN;
  t->task_signature=TASK_SIGNATURE_VAL;
  t->addr=t;
  t->gs=Gs;
  t->last_input_filter_task=Fs;
  t->next_input_filter_task=t;
  t->popup_task=Fs;
  t->put_doc=doc;
  DocPrint(doc,"U0 Third() { // alpha\t\tbeta\t  gamma\t\t\tdelta\n}\n");
  DocTop(doc);
  ahf_sep=NULL;
  ahf_split=FALSE;
  ahf_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ahf_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&AhfAlloc;
    ext[EXT_HEAPLOG_FREE]=&AhfFree;
    try {
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      text=HelpComment(t,&f,"FL:B:/Comment.HC,1");
      ahf_sep=input+14;
      section=HelpIndexStr(&cursor,"Kernel");
      ahf_sep=NULL;
      Free(section);
      section=NULL;
      section=HelpIndexStr(&cursor,"Kernel");
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      Fs->catch_except=TRUE;
    }
    ext[EXT_HEAPLOG_MALLOC]=a;
    ext[EXT_HEAPLOG_FREE]=b;
    ahf_owner=NULL;
  }
  POPFD
  if (sp==GetRSP && ahf_n==60) {
    if (MSize(text)==24 && !StrCmp(text,"alpha beta gamma delta")) bits|=1;
    if (AhfPair(0,8) && AhfSite(0,1,"StrNew") && AhfSite(0,2,"HelpComment") &&
        AhfSite(1,2,"XTalkWait") && AhfSite(1,3,"HelpComment") &&
        AhfSite(46,2,"XTalkWait") && AhfSite(46,3,"HelpComment")) bits|=2;
    for (i=10;i<46;i+=4) {
      if (ahf_size[i]!=STR_LEN || !AhfPair(i,i+2) || !AhfSite(i,2,"MStrPrint") ||
          !AhfSite(i,3,"HelpComment") || !AhfPair(prev,i+3)) break;
      prev=i+1;
    }
    if (i==46) bits|=4;
    if (ahf_size[53]==28 && ahf_size[54]==23 && ahf_ptr[54]==text &&
        AhfPair(53,55) && AhfPair(43,56) && AhfSite(54,2,"MStrUtil") &&
        AhfSite(54,3,"HelpComment")) bits|=8;
    if (ahf_split && !StrCmp(input,"XYZ;Kernel/One;Kernel/Two;") && !*cursor &&
        !StrCmp(section,"Kernel/Two") && AhfPair(57,58) &&
        AhfSite(57,1,"StrNew") && AhfSite(59,2,"HelpIndexStr")) bits|=16;
  }
  // The popup refused both jobs. No input filter owns these Adam copies.
  for (i=0;i<ahf_n;i++)
    if (ahf_size[i]>0 && AhfSite(i,2,"AStrNew")) Free(ahf_ptr[i]);
  Free(text);
  Free(section);
  Free(input);
  DocDel(doc);
  Free(t);
  if (AhfWho(FALSE)) bits|=32;
  if (AhfWho(TRUE)) bits|=64;
  "Help frames %X DONE\n",bits;
}

HelpFrames;
