// Kernel/KDefine.HC and Kernel/StrScan.HC record caller addresses.
// Observe the allocations through the guest's own heap callbacks.
#ifaot
import U0 CmpLoadDefines();
#else
extern U0 CmpLoadDefines();
#endif
CTask *df_task;
CHashTable *df_hash[400];
I64 df_flags[400];
I64 df_n,df_req[400],df_pc[400][8];
U8 *df_ptr[400],*df_outer;
Bool df_printed;
U0 DfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==df_task && df_n<400) {
    j=df_n++;
    df_hash[j]=doldoc.hash;
    df_flags[j]=doldoc.dft_de_flags[0];
    df_ptr[j]=p;
    bp=*bp;
    df_req[j]=bp[2];
    for (i=0;i<8;i++) df_pc[j][i]=Caller(i);
  }
}

U0 DfFree(U8 *p)
{
  I64 i,j;
  if (Fs==df_task && df_n<400) {
    j=df_n++;
    df_hash[j]=doldoc.hash;
    df_flags[j]=doldoc.dft_de_flags[0];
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
  if (j>=df_n || df_req[j]!=size || size>=0 && !df_ptr[j] || p && p!=df_ptr[j])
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

U8 *df_callers[6]={"SysDefinesLoad","CmpLoadDefines","GrInit1","GrInit3","GrInit4","DocInit"};
U8 *df_names[6]={
    "ST_OFF_ON\0ST_HTT_TYPES\0ST_DAYS_OF_WEEK\0ST_MONTHS\0"
      "ST_FILE_ATTRS\0ST_FILE_UTIL_FLAGS\0ST_BLKDEV_TYPES\0ST_DRV_TYPES\0"
      "ST_COLORS\0ST_INT_NAMES\0",
    "ST_RAW_TYPES\0ST_NATURAL_TYPES\0ST_INT_SIZE_TYPES\0ST_TY_TYPES\0"
      "ST_U8_REGS\0ST_U8_REX_REGS\0ST_U16_REGS\0ST_U32_REGS\0"
      "ST_U64_REGS\0ST_MM_REGS\0ST_XMM_REGS\0ST_ARG_TYPES\0"
      "ST_SEG_REGS\0ST_FSTK_REGS\0",
    "ST_SPRITE_ELEM_TYPES\0ST_SPRITE_ELEM_CODES\0",
    "ST_SPRITE_ED_MENU\0",
    "ST_SPRITE_BITMAP_MENU\0",
    "ST_DOC_CMDS\0ST_DOC_FLAGS\0ST_LINK_TYPES\0"};

Bool DfLists(U8 *names,I64 events)
{
  I64 i,j=0,bytes;
  U8 *p;
  CHashDefineStr *d,*old;
  while (*names) {
    old=HashFind(names,Fs->hash_table->next,HTT_DEFINE_STR);
    d=HashSingleTableFind(names,Fs->hash_table,HTT_DEFINE_STR);
    if (!old || !d || !old->data || !d->data || old->cnt<=0 ||
        d->data==old->data || !d->sub_idx || d->sub_idx==old->sub_idx ||
        DfAddr(d)!=DfAddr(old)) return FALSE;
    p=old->data;
    while (*p) p+=StrLen(p)+1;
    bytes=p-old->data+1;
    if (!DfList(j,names,bytes,old->cnt) || MemCmp(d->data,old->data,bytes)) return FALSE;
    for (i=0;i<old->cnt;i++)
      if (d->sub_idx[i]!=old->sub_idx[i]) return FALSE;
    j+=7;
    names+=StrLen(names)+1;
  }
  return j==events;
}

Bool DfCommands(I64 j,U8 *name,I64 type,I64 count)
{
  I64 i;
  CHashDefineStr *d=DfEntry(name);
  CHashGeneric *h;
  if (!d || d->cnt!=count) return FALSE;
  for (i=0;i<count;i++,j+=2) {
    h=HashFind(d->sub_idx[i],doldoc.hash,type);
    if (!h || h->type!=type || h->user_data0!=i ||
        !DfEvent(j,sizeof(CHashGeneric),h,"CAlloc","HashLstAdd","HashDefineLstAdd") ||
        !DfEvent(j+1,StrLen(h->str)+1,h->str,"StrNew","HashLstAdd","HashDefineLstAdd"))
      return FALSE;
  }
  return TRUE;
}

Bool DfDefaults()
{
  // Adam/DolDoc/DocInit.HC reads each command itself. PrsDocFlags
  // consumes the flag names after the plus signs.
  U8 *p="TX+T;DA+P+TRM+T+DL+DRT;CM+LE+RE;AN+T;LK+L+UL+T;MA+X+UL+T;"
        "MU+X+UL+T;BT+X+B+T;CB+CA+P+T+DRT;LS+LS+P+T+DRT;HX+P+Z;TR+TR+C+CA+UL+T;"
        "SP+T;IB+T;IS+T;SO+T;HC+T;",*end,*prev=NULL;
  Bool flag=FALSE;
  I64 j=268;
  while (*p) {
    end=StrFirstOcc(p,"+;");
    if (!end || df_ptr[j]!=prev) return FALSE;
    if (flag) {
      if (!DfEvent(j,-1,prev,"Lex","PrsDocFlags") ||
          !DfEvent(j+1,end-p+1,NULL,"StrNew","Lex","PrsDocFlags")) return FALSE;
    } else if (!DfEvent(j,-1,prev,"Lex") ||
               !DfEvent(j+1,end-p+1,NULL,"StrNew","Lex")) return FALSE;
    flag=*end=='+';
    p=end+1;
    prev=df_ptr[j+1];
    j+=2;
  }
  return j==384 && DfEvent(j,-1,df_ptr[267],"LexFilePop","CmpCtrlDel") &&
         DfEvent(j+1,-1,df_ptr[266],"LexFilePop","CmpCtrlDel") &&
         !df_ptr[386] && DfEvent(386,-1,NULL,"CmpCtrlDel") &&
         DfEvent(387,-1,prev,"CmpCtrlDel") &&
         !df_ptr[388] && DfEvent(388,-1,NULL,"CmpCtrlDel") &&
         !df_ptr[389] && DfEvent(389,-1,NULL,"CmpCtrlDel") &&
         DfEvent(390,-1,df_ptr[265],"CmpCtrlDel");
}

Bool DfDocInit(CHashTable *old)
{
  I64 i;
  CHashTable *table=doldoc.hash;
  if (df_n!=391 || !table || table==old || table->mask!=511) return FALSE;
  for (i=0;i<df_n;i++)
    if (i<23 && df_hash[i]!=old || i>=23 && df_hash[i]!=table ||
        df_flags[i]!=(i<265 || i>=272)) return FALSE;
  return DfLists(df_names[5],21) &&
         DfEvent(21,sizeof(CHashTable),table,"CAlloc","HashTableNew") &&
         DfEvent(22,512*8,table->body,"CAlloc","HashTableNew") &&
         DfCommands(23,"ST_DOC_CMDS",DHT_DOC_CMD,43) &&
         DfCommands(109,"ST_DOC_FLAGS",DHT_DOC_FLAG,62) &&
         DfCommands(233,"ST_COLORS",DHT_COLOR,16) &&
         DfEvent(265,sizeof(CCmpCtrl),NULL,"CAlloc","CmpCtrlNew") &&
         DfEvent(266,sizeof(CLexFile),NULL,"CAlloc","LexFilePush","CmpCtrlNew") &&
         DfEvent(267,11,NULL,"StrNew","CmpCtrlNew") && DfDefaults;
}

Bool DfTrace(I64 k)
{
  I64 j,sp=GetRSP;
  CDate date=0;
  U8 *end=NULL,*name=df_docs;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U0 (*load)();
  CHashTable *old=doldoc.hash;
  load=&SysDefinesLoad;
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
      case 7: (*load)();break;
      case 8: CmpLoadDefines;break;
      case 9: GrInit1;break;
      case 10: GrInit3;break;
      case 11: GrInit4;break;
      case 12: DocInit;break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  df_task=NULL;
  if (GetRSP!=sp) return FALSE;
  if (k>=7) {
    df_outer=df_callers[k-7];
    if (k==12) return DfDocInit(old);
    return DfLists(df_names[k-7],df_n);
  }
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

I64 DfListFrames()
{
  I64 i,mask=0;
  CDolDocGlbls saved;
  CHash *h;
  CHashTable *table=HashTableNew(64),*cmds;
  MemCpy(&saved,&doldoc,sizeof(CDolDocGlbls));
  table->next=Fs->hash_table;
  Fs->hash_table=table;
  for (i=0;i<6;i++)
    if (DfTrace(i+7)) Bts(&mask,i);
  Fs->hash_table=table->next;
  table->next=NULL;
  cmds=doldoc.hash;
  MemCpy(&doldoc,&saved,sizeof(CDolDocGlbls));
  if (cmds && cmds!=saved.hash) {
    // The command bits overlap symbol types understood by HashDel.
    for (i=0;i<=cmds->mask;i++)
      for (h=cmds->body[i];h;h=h->next)
        h->type=0;
    HashTableDel(cmds);
  }
  HashTableDel(table);
  return mask;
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
  "Define links %X %d %X DONE\n",mask,boot,DfListFrames;
}
DefineLinks;
