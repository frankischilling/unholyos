// Kernel/KDefine.HC and Kernel/StrScan.HC record caller addresses.
// Observe the allocations through the guest's own heap callbacks.
CTask *df_task;
I64 df_n,df_req[160],df_pc[160][8];
U8 *df_ptr[160],*df_outer;
Bool df_printed;
U0 DfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==df_task && df_n<160) {
    j=df_n++;
    df_ptr[j]=p;
    bp=*bp;
    df_req[j]=bp[2];
    for (i=0;i<8;i++) df_pc[j][i]=Caller(i);
  }
}

U0 DfFree(U8 *p)
{
  I64 i,j;
  if (Fs==df_task && df_n<160) {
    j=df_n++;
    df_req[j]=-1;
    df_ptr[j]=p;
    for (i=0;i<8;i++) df_pc[j][i]=Caller(i);
  }
}

Bool DfSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && h->str && !StrCmp(h->str,name);
}

I64 DfAddr(CHashDefineStr *d)
{
  if (d && d->src_link && !StrNCmp(d->src_link,"AD:0x",5))
    return Str2I64(d->src_link+5,16);
  return 0;
}

CHashDefineStr *DfEntry(U8 *name)
{
  return HashFind(name,Fs->hash_table,HTT_DEFINE_STR);
}

Bool DfEvent(I64 j,I64 size,U8 *p,...)
{
  I64 i,n=2;
  if (j>=df_n || df_req[j]!=size || !df_ptr[j] || p && p!=df_ptr[j])
    return FALSE;
  if (size<0) {
    if (!DfSite(df_pc[j][1],"Free")) return FALSE;
  } else if (!DfSite(df_pc[j][1],"MAlloc")) return FALSE;
  for (i=0;i<argc;i++)
    if (!DfSite(df_pc[j][n++],argv[i])) return FALSE;
  if (df_printed && !DfSite(df_pc[j][n++],"DefinePrint")) return FALSE;
  if (df_outer && !DfSite(df_pc[j][n++],df_outer)) return FALSE;
  return DfSite(df_pc[j][n],"DfTrace");
}

Bool DfScalar(I64 j,U8 *name)
{
  CHashDefineStr *d=DfEntry(name);
  U8 *fun="DefineLoad";
  if (!DfAddr(d) || d->cnt!=-1 || !d->data ||
      !df_printed && !DfSite(DfAddr(d),"DfTrace")) return FALSE;
  return DfEvent(j,sizeof(CHashDefineStr),d,"CAlloc",fun) &&
         DfEvent(j+1,StrLen(name)+1,d->str,"StrNew",fun) &&
         DfEvent(j+2,StrLen(d->data)+1,d->data,"StrNew",fun) &&
         DfEvent(j+3,144,NULL,"StrPrintJoin","MStrPrint",fun) &&
         DfEvent(j+4,StrLen(d->src_link)+1,d->src_link,"StrNew","MStrPrint",fun) &&
         DfEvent(j+5,-1,df_ptr[j+3],"MStrPrint",fun);
}

Bool DfList(I64 j,U8 *name,I64 bytes,I64 cnt)
{
  CHashDefineStr *d=DfEntry(name);
  U8 *fun="DefineLstLoad",*parent="DfTrace";
  if (df_outer) parent=df_outer;
  return DfAddr(d) && DfSite(DfAddr(d),parent) && d->cnt==cnt &&
         DfEvent(j,sizeof(CHashDefineStr),d,"CAlloc",fun) &&
         DfEvent(j+1,StrLen(name)+1,d->str,"StrNew",fun) &&
         DfEvent(j+2,144,NULL,"StrPrintJoin","MStrPrint",fun) &&
         DfEvent(j+3,StrLen(d->src_link)+1,d->src_link,"StrNew","MStrPrint",fun) &&
         DfEvent(j+4,-1,df_ptr[j+2],"MStrPrint",fun) &&
         DfEvent(j+5,bytes,d->data,fun) && DfEvent(j+6,cnt*8,d->sub_idx,fun);
}

Bool DfPrinted(I64 j,U8 *name)
{
  df_printed=TRUE;
  if (DfAddr(DfEntry(name))!=DfAddr(DfEntry("DD_KERNEL")) ||
      !DfEvent(j,144,NULL,"StrPrintJoin") || !DfScalar(j+1,name) ||
      !DfEvent(j+7,-1,df_ptr[j])) return FALSE;
  df_printed=FALSE;
  return TRUE;
}

Bool DfDate(I64 j,I64 len)
{
  return DfEvent(j,len,NULL,"StrNew","MStrUtil","Str2Date") &&
         DfEvent(j+1,len,NULL,"StrNew","MStrUtil","Str2Date") &&
         DfEvent(j+2,-1,df_ptr[j],"MStrUtil","Str2Date") &&
         DfEvent(j+3,len,NULL,"StrNew","Str2Date") &&
         DfEvent(j+4,-1,df_ptr[j+1],"Str2Date") &&
         DfEvent(j+5,-1,df_ptr[j+3],"Str2Date");
}

U8 *df_docs="DD_OS_NAME_VERSION\0DD_TEMPLEOS_AGE\0DD_KERNEL\0DD_KERNEL_END\0"
    "DD_TEMPLEOS_LOC\0DD_MP_VECT\0DD_MP_VECT_END\0DD_SYS_FIXED_AREA_BASE\0"
    "DD_SYS_FIXED_AREA_END\0DD_MEM_HEAP_BASE\0DD_MEM_HEAP_LIMIT\0DD_MEM_MIN_MEG\0"
    "DD_UNCACHED_ALIAS\0DD_PHYSICAL_SPACE_END\0DD_MAPPED_SPACE_END\0DD_JIFFY_HZ\0";
U8 *df_boot="DD_BOOT_HIGH_LOC_DVD\0DD_BOOT_HIGH_LOC_DVD_END\0DD_BOOT_HIGH_LOC_HD\0"
    "DD_BOOT_HIGH_LOC_MHD\0DD_BOOT_HIGH_LOC_MHD2\0";

Bool DfLinks(U8 *names)
{
  I64 pc=DfAddr(DfEntry("DD_KERNEL"));
  if (!pc || !DfSite(pc,"DefinePrint")) return FALSE;
  while (*names) {
    if (DfAddr(DfEntry(names))!=pc) return FALSE;
    names+=StrLen(names)+1;
  }
  return TRUE;
}

Bool DfBooks()
{
  I64 a=DfAddr(DfEntry("ST_BIBLE_BOOKS")),b=DfAddr(DfEntry("ST_BIBLE_BOOK_LINES"));
  return a && b && a!=b && DfSite(a,"BibleInit") && DfSite(b,"BibleInit");
}

Bool DfTrace(I64 k)
{
  I64 j,sp=GetRSP;
  CDate date=0;
  U8 *end=NULL,*name=df_docs;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  df_task=Fs;
  df_n=0;
  df_outer=NULL;
  df_printed=FALSE;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&DfAlloc;
    ext[EXT_HEAPLOG_FREE]=&DfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (k) {
      case 0: DefineLoad("DFA","hello");break;
      case 1: DefineLstLoad("DFB","Ab\0@Skip\0Cat\0");break;
      case 2: DefinePrint("DFC","%d",42);break;
      case 3: LoadDocDefines;break;
      case 4: BibleInit;break;
      case 5: end=StrScan("08/01/2003","%D",&date);break;
      case 6: date=Str2Date("8/1/2003");break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  df_task=NULL;
  if (GetRSP!=sp) return FALSE;
  switch (k) {
    case 0: return df_n==6 && DfScalar(0,"DFA") && !StrCmp(Define("DFA"),"hello");
    case 1: return df_n==7 && DfList(0,"DFB",14,2) && !StrCmp(DefineSub(1,"DFB"),"Cat");
    case 2: return df_n==8 && DfPrinted(0,"DFC") && !StrCmp(Define("DFC"),"42");
    case 3:
      if (df_n!=134) return FALSE;
      df_outer="LoadDocDefines";
      j=0;
      while (*name) {
        if (!DfPrinted(j,name)) return FALSE;
        j+=8;
        if (j==8) {
          if (!DfDate(j,9)) return FALSE;
          j+=6;
        }
        name+=StrLen(name)+1;
      }
      return j==df_n;
    case 4:
      df_outer="BibleInit";
      return df_n==22 && DfBooks && DfList(0,"ST_BIBLE_BOOKS",563,66) &&
             DfList(7,"ST_BIBLE_BOOK_LINES",400,67) && DfPrinted(14,"ST_BIBLE_LINES");
    case 5:
      if (df_n!=8 || !end || *end || date!=Str2Date("8/1/2003") ||
          !DfEvent(0,11,NULL,"StrScan") || !DfEvent(7,-1,df_ptr[0],"StrScan"))
        return FALSE;
      df_outer="StrScan";
      return DfDate(1,11);
    case 6:
      return df_n==6 && date==Str2Date("08/01/2003") && DfDate(0,9);
  }
  return FALSE;
}

U0 DefineLinks()
{
  I64 i,mask=0,boot=0;
  U8 *name;
  if (DfLinks(df_docs) && DfLinks("ST_BIBLE_LINES\0")) mask|=0x80;
  // The VMware pair stops before MakeHome. The terminal runs after
  // MakeBoot has published all five names. Count any early entries.
  for (name=df_boot;*name;name+=StrLen(name)+1)
    if (DfEntry(name)) boot++;
  name=df_docs;
  if (DfLinks(df_boot)) mask|=0x100;
  if (DfBooks) mask|=0x200;
  for (i=0;i<7;i++)
    if (DfTrace(i)) Bts(&mask,i);
  if (mask&1) HashRemDel(DfEntry("DFA"),Fs->hash_table);
  if (mask&2) HashRemDel(DfEntry("DFB"),Fs->hash_table);
  if (mask&4) HashRemDel(DfEntry("DFC"),Fs->hash_table);
  if (mask&8)
    while (*name) {
      HashRemDel(DfEntry(name),Fs->hash_table);
      name+=StrLen(name)+1;
    }
  if (mask&16) {
    HashRemDel(DfEntry("ST_BIBLE_BOOKS"),Fs->hash_table);
    HashRemDel(DfEntry("ST_BIBLE_BOOK_LINES"),Fs->hash_table);
    HashRemDel(DfEntry("ST_BIBLE_LINES"),Fs->hash_table);
  }
  "Define links %X %d DONE\n",mask,boot;
}
DefineLinks;
