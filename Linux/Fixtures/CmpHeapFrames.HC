// Trace CmpBuf, CmpJoin and assembler fixups in Terry A. Davis's Compiler/CMain.HC.
// Compare the first allocations by address after disabling the hooks.
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);

CTask *jh_owner;
CHashTable *jh_alt=NULL;
I64 jh_n,jh_pc[512][5],jh_size[512];
U8 *jh_ptr[512];

U0 JhAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==jh_owner && jh_n<512) {
    j=jh_n++;
    bp=*bp;
    jh_size[j]=bp[2];
    // The export belongs in the table in effect after CAlloc returns.
    if (jh_alt && j==9 && jh_size[j]==sizeof(CHashExport))
      Fs->hash_table=jh_alt;
    jh_ptr[j]=p;
    for (i=0;i<5;i++) jh_pc[j][i]=Caller(i+1);
  }
}

U0 JhFree(U8 *p)
{
  I64 i,j;
  if (Fs==jh_owner && jh_n<512) {
    j=jh_n++;
    jh_size[j]=-1;
    jh_ptr[j]=p;
    for (i=0;i<5;i++) jh_pc[j][i]=Caller(i+1);
  }
}

Bool JhSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(jh_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

I64 JhOne(Bool fail)
{
  U8 *old_a=ext[EXT_HEAPLOG_MALLOC],*old_f=ext[EXT_HEAPLOG_FREE],*src="";
  CCmpCtrl *cc=Fs->last_cc;
  CExcept *ex=Fs->last_except;
  CAOT *a=NULL;
  I64 i,j,sp,mask=0,bits=0,err=-1,warn=-1;
  Bool old;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  // LexExcept enters the debugger before Adam starts serving jobs.
  // Throw the tag directly to exercise the handler during startup too.
  if (fail) src="#exe {throw('Compiler');}";
  old=Silent(TRUE);
  jh_owner=Fs;
  jh_n=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&JhAlloc;
    ext[EXT_HEAPLOG_FREE]=&JhFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    a=CmpBuf(src,,&err,&warn);
  } catch
    Fs->catch_except=TRUE;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=old_a;
  ext[EXT_HEAPLOG_FREE]=old_f;
  Silent(old);
  if (jh_n<12 || jh_n>=512) return 0;
  if (GetRSP==sp && Fs->last_cc==cc && Fs->last_except==ex && !warn &&
      err==fail && ((fail && !a) || (!fail && a==jh_ptr[4]))) bits|=1;
  if (jh_size[0]==sizeof(CCmpCtrl) && JhSite(0,0,"MAlloc") && JhSite(0,1,"CAlloc") &&
      JhSite(0,2,"CmpCtrlNew") && JhSite(0,3,"CmpBuf")) bits|=2;
  if (jh_size[3]==sizeof(CLexHashTableContext) &&
      JhSite(3,1,"CmpJoin") && JhSite(3,2,"CmpBuf")) bits|=4;
  if (jh_size[4]==sizeof(CAOT) && jh_size[5]==sizeof(CAOTCtrl) &&
      jh_size[6]==sizeof(CAOTBinBlk) && JhSite(6,2,"CmpJoin")) bits|=8;
  if (jh_size[8]==1024*sizeof(U8 *) && jh_size[10]==16*sizeof(U8 *) &&
      JhSite(7,2,"HashTableNew") && JhSite(9,3,"CmpJoin")) bits|=16;
  if (jh_size[11]==sizeof(CExcept) && JhSite(11,1,"SysTry") &&
      JhSite(11,2,"CmpJoin") && JhSite(11,3,"CmpBuf")) bits|=32;
  for (j=12;j<jh_n;j++)
    if (jh_size[j]==-1) {
      for (i=0;i<12;i++)
        if (jh_ptr[i]==jh_ptr[j]) Bts(&mask,i);
      if (jh_ptr[j]==jh_ptr[11] && JhSite(j,1,"SysUntry") &&
          JhSite(j,2,"CmpJoin") && JhSite(j,3,"CmpBuf")) bits|=64;
      if (jh_ptr[j]==jh_ptr[6] && JhSite(j,1,"LinkedLstDel") &&
          JhSite(j,2,"CmpJoin") && JhSite(j,3,"CmpBuf")) bits|=128;
    }
  // On error, free the context copy, both AOT records, bin and handler.
  // On success only the returned CAOT remains.
  if ((fail && mask==0x878) || (!fail && mask==0xFEF)) bits|=256;
  Free(a);
  return bits;
}

extern U0 CmpFixUpJITAsm(CCmpCtrl *cc,CAOT *aot);
extern U0 CmpFixUpAOTAsm(CCmpCtrl *cc,CAOT *aot);
extern U0 COCInit(CCmpCtrl *cc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);

CAOTImportExport *JhSiteAdd(CAOT *a,I64 ty,I64 rip,U8 *name=NULL,I64 flags=0)
{
  CAOTImportExport *ie=CAlloc(sizeof(CAOTImportExport));
  ie->aot=a;
  ie->type=ty;
  ie->rip=rip;
  ie->flags=flags;
  if (name)
    ie->str=StrNew(name);
  QueIns(ie,a->last_ie);
  return ie;
}

CAOT *JhBlock(U8 *buf)
{
  CAOT *a=CAlloc(sizeof(CAOT));
  CAOTAbsAddr *ad;
  I64 i,p=0;
  QueInit(a);
  QueInit(&a->next_ie);
  a->buf=buf;
  a->rip=7;
  a->aot_U8s=100;
  for (i=0;i<8;i++) {
    ad=CAlloc(sizeof(CAOTAbsAddr));
    ad->next=a->abss;
    a->abss=ad;
    ad->type=i;
    ad->rip=p;
    p+=1<<(i>>1);
  }
  return a;
}

// Capture Print through a key device without writing to the test document.
I64 jh_match;
Bool jh_aot;
Bool JhString(U8 *s)
{
  I64 j;
  U8 *expected;
  if (Fs!=jh_owner || jh_n>=3) return FALSE;
  if (jh_n || jh_aot) expected="Unresolved Reference:jhMissing\n";
  else expected="Unresolved Reference:JhMissingImport\n";
  if (!StrCmp(s,expected)) jh_match++;
  for (j=0;j<5;j++) jh_pc[jh_n][j]=Caller(j);
  jh_n++;
  return TRUE;
}

I64 JhFix(Bool aot,Bool missing)
{
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  CCmpCtrl *cc=CmpCtrlNew("fix;",CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  U8 *buf=CAlloc(256),*b=buf+7,*want[22],*name=NULL,*link=NULL;
  CAOT *a=JhBlock(buf),parent;
  CAOTImportExport *ie;
  CAOTAbsAddr *ad;
  CCodeMisc *lb;
  CHashExport *sym;
  CHashTable *saved=Fs->hash_table;
  CKeyDevEntry *hook;
  U8 *old_a=ext[EXT_HEAPLOG_MALLOC],*old_f=ext[EXT_HEAPLOG_FREE];
  U8 *site="CmpFixUpJITAsm";
  I64 i,j,n,sp,bits=0;

  Lex(cc);
  COCInit(cc);
  QueInit(&parent);
  QueInit(&parent.next_ie);
  if (aot) {
    site="CmpFixUpAOTAsm";
    cc->aotc=ctrl;
    ctrl->rip=250;
    a->parent_aot=&parent;
  } else
    QueIns(a,&parent);
  MemSet(want,0,sizeof(want));
  if (missing) {
    if (!aot) JhSiteAdd(a,IET_IMM_I64,40,"JhMissingImport");
    ie=JhSiteAdd(a,IET_REL_I8,50,"jhMissing",IEF_GOTO_LABEL);
    hook=KeyDevAdd(NULL,&JhString,0x10000000);
  } else {
    lb=COCMiscNew(cc,CMT_GOTO_LABEL);
    lb->flags=CMF_DEFINED;
    lb->str=StrNew("jhDone");
    lb->addr=100;
    if (aot) {
      n=6;
      want[1]=ie=JhSiteAdd(a,IET_REL_I8,30,"jhDone",IEF_GOTO_LABEL);
      name=ie->str;
      want[0]=ie->src_link=StrNew("AD:0x1234");
      want[3]=JhSiteAdd(a,IET_REL_I16,31);
      want[5]=JhSiteAdd(a,IET_IMM_I64,33);
    } else {
      n=22;
      jh_alt=HashTableNew(8);
      jh_alt->next=saved;
      ad=a->abss;
      for (i=0;i<8;i++,ad=ad->next) want[i]=ad;
      want[11]=ie=JhSiteAdd(a,IET_REL32_EXPORT,64,"JhExport");
      link=ie->src_link=StrNew("AD:0x1234");
      want[14]=ie=JhSiteAdd(a,IET_IMM_I64,40,"JhExport");
      want[17]=ie->str;
      want[16]=ie=JhSiteAdd(a,IET_REL_I16,48);
      want[15]=ie->src_link=StrNew("AD:0x4321");
      want[19]=ie=JhSiteAdd(a,IET_REL_I8,50,"jhDone",IEF_GOTO_LABEL);
      want[20]=ie->str;
      want[21]=a;
    }
  }

  jh_owner=Fs;
  jh_match=jh_n=0;
  jh_aot=aot;
  sp=GetRSP;
  PUSHFD
  CLI
  if (!missing) {
    ext[EXT_HEAPLOG_MALLOC]=&JhAlloc;
    ext[EXT_HEAPLOG_FREE]=&JhFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  }
  if (aot) CmpFixUpAOTAsm(cc,a);
  else CmpFixUpJITAsm(cc,a);
  if (!missing) {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=old_a;
    ext[EXT_HEAPLOG_FREE]=old_f;
  }
  Fs->hash_table=saved;
  POPFD
  jh_owner=NULL;
  if (sp==GetRSP) bits|=1;
  if (missing) {
    KeyDevRem(hook);
    if (aot) n=1;
    else n=2;
    if (jh_n==n && jh_match==n) bits|=2;
    for (i=0;i<n;i++)
      if (!JhSite(i,0,"JhString") || !JhSite(i,1,"PutS") || !JhSite(i,2,"Print") ||
          !JhSite(i,3,site) || !JhSite(i,4,"JhFix")) break;
    if (i==n) bits|=4;
    // The AOT relative field loses rip2 (257) before it moves to the parent.
    if (((aot && b[50]==255) || (!aot && !b[50])) && !*(b+40)(I64 *)) bits|=8;
    if (aot) {
      if (parent.next_ie==ie && !ie->aot && ie->rip==307) bits|=16;
      QueRem(ie);
      Free(ie->str);
      Free(ie);
    } else if (parent.next==&parent) bits|=16;
  } else {
    if (aot) {
      if (lb->use_cnt==1 && b[30]==62 && b[31]==60 && !b[32] &&
          *(b+33)(I64 *)==buf+100) bits|=2;
      Free(name);
    } else {
      sym=HashSingleTableFind("JhExport",jh_alt,HTT_EXPORT_SYS_SYM);
      want[9]=sym;
      if (sym && sym->src_link==link && sym->val==b+64 &&
          *(b+40)(I64 *)==b+64 && *(b+48)(I16 *)==14 && b[50]==42) bits|=2;
      if (!sym && (sym=HashSingleTableFind("JhExport",saved,HTT_EXPORT_SYS_SYM)))
        HashRemDel(sym,saved);
      HashTableDel(jh_alt);
      jh_alt=NULL;
    }
    if (jh_n==n) bits|=4;
    for (i=0;i<n;i++) {
      if (jh_ptr[i]!=want[i]) break;
      if (!aot && i==9) {
        if (jh_size[i]!=sizeof(CHashExport)) break;
      } else if (jh_size[i]!=-1) break;
    }
    if (i==n) bits|=8;
    for (i=0;i<n;i++) {
      j=1;
      if (!aot && i==9) {
        if (!JhSite(i,0,"MAlloc") || !JhSite(i,j++,"CAlloc")) break;
      } else if (!JhSite(i,0,"Free")) break;
      if (!JhSite(i,j++,site) || !JhSite(i,j,"JhFix")) break;
    }
    if (i==n) bits|=16;
  }
  if (aot) {
    LinkedLstDel(ctrl->abss);
    Free(a);
  }
  cc->aotc=NULL;
  Free(ctrl);
  Free(buf);
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  return bits;
}

U0 CmpHeapFrames()
{
  I64 bad=JhOne(TRUE),good=JhOne(FALSE),
      jit=JhFix(FALSE,FALSE),aot=JhFix(TRUE,FALSE),
      jit_err=JhFix(FALSE,TRUE),aot_err=JhFix(TRUE,TRUE);
  "\nCmp heap frames %X %X %X %X %X %X DONE\n",bad,good,jit,aot,jit_err,aot_err;
}

CmpHeapFrames;
