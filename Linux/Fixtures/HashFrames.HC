// Terry A. Davis's Kernel/KHashB.HC and Compiler/LexLib.HC.
// Observe the guest's allocations and releases on the caller's stack.
CTask *hf_task;
I64 hf_n,hf_req[96],hf_pc[96][11];
U8 *hf_p[96];

U0 HfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==hf_task && hf_n<96) {
    j=hf_n++;
    hf_p[j]=p;
    bp=*bp;
    hf_req[j]=bp[2];
    for (i=0;i<11;i++) hf_pc[j][i]=Caller(i);
  }
}

U0 HfFree(U8 *p)
{
  I64 i,j;
  if (Fs==hf_task && hf_n<96) {
    j=hf_n++;
    hf_p[j]=p;
    hf_req[j]=-1;
    for (i=0;i<11;i++) hf_pc[j][i]=Caller(i);
  }
}

U8 *HfName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(hf_pc[j][i],&off);
  if (h && h->str && off>0) return h->str;
  return "?";
}

U8 *hf_outer;

Bool HfEvent(I64 j,I64 size,U8 *p,...)
{
  I64 i,n=2;
  if (j>=hf_n || hf_req[j]!=size || hf_p[j]!=p || size>=0 && !p)
    return FALSE;
  if (size<0) {
    if (StrCmp(HfName(j,1),"Free")) return FALSE;
  } else if (StrCmp(HfName(j,1),"MAlloc")) return FALSE;
  for (i=0;i<argc;i++)
    if (StrCmp(HfName(j,n++),argv[i])) return FALSE;
  if (hf_outer && StrCmp(HfName(j,n++),hf_outer)) return FALSE;
  return !StrCmp(HfName(j,n),"HfTrace");
}

Bool HfEntry(I64 j,U8 **p,I64 len,U8 *caller)
{
  return HfEvent(j,sizeof(CHashGeneric),p[j],"CAlloc",caller) &&
         HfEvent(j+1,len,p[j+1],"StrNew",caller);
}

Bool HfDelete(I64 j,U8 *p)
{
  return HfEvent(j,-1,p,"HashDel","HashRemDel");
}

Bool HfSource(CHashSrcSym *h,U8 **p,I64 len)
{
  return hf_n==6 && h->type&HTF_PRIVATE && !StrCmp(h->idx,"Hash test") &&
         HfEvent(0,-1,p[0],"HashSrcFileSet") &&
         HfEvent(1,144,hf_p[1],"StrPrintJoin","MStrPrint","HashSrcFileSet") &&
         HfEvent(2,len,h->src_link,"StrNew","MStrPrint","HashSrcFileSet") &&
         HfEvent(3,-1,hf_p[1],"MStrPrint","HashSrcFileSet") &&
         HfEvent(4,-1,p[4],"HashSrcFileSet") &&
         HfEvent(5,10,h->idx,"StrNew","HashSrcFileSet");
}

Bool HfRelease(I64 k,U8 **p)
{
  I64 j;
  if (k==10 && hf_n!=3 || k==11 && hf_n!=1 || k==12 && hf_n!=5 ||
      k<10 && hf_n!=13) return FALSE;
  for (j=0;j<hf_n;j++) {
    if (k==6 && j==4 || k==7 && j==5) {
      if (!HfEvent(j,-1,p[j],"LinkedLstDel","HashDel")) return FALSE;
    } else if (k==6 && j>=5 && j<=11 || k==8 && j>=4 && j<=11) {
      if (k==6 && j==6) {
        if (!HfEvent(j,-1,p[j],"LinkedLstDel","MemberLstDel",
              "ClassMemberLstDel","HashDel")) return FALSE;
      } else if (k==8 && j>4 && j<11) {
        if (!HfEvent(j,-1,p[j],"HashDel","MemberLstDel",
              "ClassMemberLstDel","HashDel")) return FALSE;
      } else if (!HfEvent(j,-1,p[j],"MemberLstDel","ClassMemberLstDel","HashDel"))
        return FALSE;
    } else if (k==7 && j>=6 && j<=11) {
      if (!HfEvent(j,-1,p[j],"HashDel","HashDel")) return FALSE;
    } else if (!HfEvent(j,-1,p[j],"HashDel")) return FALSE;
  }
  return TRUE;
}

Bool HfTrace(I64 k)
{
  I64 j,sp=GetRSP,old=0,val=0;
  Bool ok=FALSE;
  U8 *p[16];
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  CHashGeneric *g=NULL;
  CHashTable *table=HashTableNew(1);
  CHashSrcSym *h=CAlloc(sizeof(CHashSrcSym));
  CCmpCtrl *cc=CAlloc(sizeof(CCmpCtrl));
  CLexFile *file=CAlloc(sizeof(CLexFile));
  CHashDefineStr *d=NULL;
  CHashExport *exp=NULL;
  CHashGlblVar *var=NULL;
  CHashClass *cls=NULL;
  CHashFun *fun;
  CMemberLst *member;
  CMemberLstMeta *meta;
  CCmpCtrl *save=Fs->last_cc;
  cc->lex_include_stk=file;
  cc->opts=1<<OPTf_KEEP_PRIVATE;
  cc->cur_help_idx="Hash test";
  file->full_name="T:/Probe.HC";
  file->line_num=17;
  h->idx=StrNew("old");
  h->src_link=StrNew("FL:old,1");
  MemSet(p,0,sizeof(p));
  if (k==4) d=DefineLoad("HF_PUBLIC","42");
  if (k==3 || k==4) {
    if (k==4) {
      p[0]=d->src_link;
      p[4]=d->idx;
    } else {
      p[0]=h->src_link;
      p[4]=h->idx;
    }
  }
  if (k==2) {
    p[8]=table->body;
    p[9]=table;
  }
  if (k==5 || k==9) {
    exp=CAlloc(sizeof(CHashExport));
    p[0]=exp->str=StrNew("X");
    if (k==5) {
      exp->type=HTT_EXPORT_SYS_SYM;
      p[1]=exp->src_link=StrNew("FL:Old.HC,1");
      p[4]=exp->dbg_info=CAlloc(24);
      p[5]=exp;
    } else
      p[1]=exp;
    HashAdd(exp,table);
    g=CAlloc(sizeof(CHashGeneric));
    g->str=StrNew("P");
    g->type=HTT_KEYWORD;
    HashAdd(g,table);
    var=CAlloc(sizeof(CHashGlblVar));
    var->type=HTT_GLBL_VAR;
    var->str=StrNew("X");
    HashAdd(var,table);
  }
  if (k==6) {
    cls=CAlloc(sizeof(CHashClass));
    cls->type=HTT_CLASS;
    cls->str=StrNew("HC");
    cls->ie_lst=CAlloc(16);
    cls->member_lst_and_root=member=CAlloc(sizeof(CMemberLst));
    member->str=StrNew("M");
    member->dim.next=CAlloc(sizeof(CArrayDim));
    member->flags=MLF_STR_DFT_AVAILABLE;
    member->dft_val=StrNew("Default");
    member->meta=meta=CAlloc(sizeof(CMemberLstMeta));
    meta->str=StrNew("A");
    meta->flags=MLMF_IS_STR;
    meta->user_data=StrNew("value");
    p[0]=cls->str;
    p[4]=cls->ie_lst;
    p[5]=member->str;
    p[6]=member->dim.next;
    p[7]=member->dft_val;
    p[8]=meta->str;
    p[9]=meta->user_data;
    p[10]=meta;
    p[11]=member;
    p[12]=cls;
  }
  if (k==7) {
    var=CAlloc(sizeof(CHashGlblVar));
    var->type=HTT_GLBL_VAR;
    var->str=StrNew("fp");
    var->data_addr=CAlloc(8);
    var->dim.next=CAlloc(sizeof(CArrayDim));
    p[0]=var->str;
    p[4]=var->data_addr;
    p[5]=var->dim.next;
    p[12]=var;
  }
  if (k==8) {
    p[12]=cls=CAlloc(sizeof(CHashClass));
    cls->type=HTT_CLASS;
    p[0]=cls->str=StrNew("CH");
    p[11]=cls->member_lst_and_root=member=CAlloc(sizeof(CMemberLst));
    p[4]=member->str=StrNew("callback");
    member->flags=MLF_FUN;
  }
  if (k==7 || k==8) {
    fun=CAlloc(2*sizeof(CHashFun));
    fun->type=HTT_FUN;
    fun[1].ptr_stars_cnt=1;
    if (k==7) {
      var->fun_ptr=&fun[1];
      j=6;
    } else {
      member->fun_ptr=&fun[1];
      j=5;
    }
    p[j]=fun->str=StrNew("test");
    p[j+5]=fun;
  }
  if (k==10 || k==11) {
    g=CAlloc(sizeof(CHashGeneric));
    if (k==10) {
      g->type=HTT_FILE;
      p[0]=g->str=StrNew("File");
      p[1]=g->user_data0=CAlloc(24);
      p[2]=g;
    } else {
      g->type=HTT_DICT_WORD;
      g->str="literal";
      p[0]=g;
    }
  }
  if (k==12) {
    p[4]=var=CAlloc(sizeof(CHashGlblVar));
    var->type=HTT_GLBL_VAR;
    p[0]=var->str=StrNew("alias");
    var->flags=GVF_ALIAS;
    var->data_addr=&val;
  }
  hf_task=Fs;
  hf_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&HfAlloc;
    ext[EXT_HEAPLOG_FREE]=&HfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (k) {
      case 0:
        g=HashGenericAdd("HF_MOD",HTT_MODULE,11,22,33);
        p[0]=g;
        p[1]=g->str;
        val=HashRemDel(g,Fs->hash_table);
        break;
      case 1:
        g=FramePtrAdd("HF_PTR",11);
        p[0]=g;
        p[1]=g->str;
        old=FramePtrSet("HF_PTR",42);
        val=FramePtrDel("HF_PTR");
        break;
      case 2:
        HashLstAdd("X\0@Y\0",HTT_KEYWORD,table);
        g=table->body[0];
        p[2]=g;
        p[3]=g->str;
        p[0]=g->next;
        p[1]=g->next->str;
        HashTableDel(table);
        table=NULL;
        break;
      case 3: HashSrcFileSet(cc,h,-20);break;
      case 4:
        Fs->last_cc=cc;
        g=HashPublic("HF_PUBLIC",HTT_DEFINE_STR);
        Fs->last_cc=save;
        break;
      case 5: case 9: val=HashTablePurge(table);break;
      case 6: case 8: HashDel(cls);break;
      case 7: case 12: HashDel(var);break;
      case 10: case 11: HashDel(g);break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  hf_task=NULL;
  hf_outer=NULL;
  if (GetRSP==sp)
    switch (k) {
      case 0: case 1:
        if (k) hf_outer="FramePtrAdd";
        ok=hf_n==4 && HfEntry(0,p,7,"HashGenericAdd");
        if (k) hf_outer="FramePtrDel";
        ok=ok && HfDelete(2,p[1]) && HfDelete(3,p[0]) &&
              (k && old==11 && val==42 || !k && val==1);
        break;
      case 2:
        ok=hf_n==10 && HfEntry(0,p,2,"HashLstAdd") &&
              HfEntry(2,p,2,"HashLstAdd");
        for (j=4;j<8;j++)
          if (!HfEvent(j,-1,p[7-j],"HashDel","HashTableDel")) ok=FALSE;
        ok=ok && HfEvent(8,-1,p[8],"HashTableDel") &&
                 HfEvent(9,-1,p[9],"HashTableDel");
        break;
      case 3:
        ok=HfSource(h,p,17) && !StrCmp(h->src_link,"FL:T:/Probe.HC,1");
        break;
      case 4:
        hf_outer="HashPublic";
        ok=g==d && d->type&HTF_PUBLIC && HfSource(d,p,18) &&
              !StrCmp(d->src_link,"FL:T:/Probe.HC,17");
        break;
      case 5: case 9:
        hf_outer="HashTablePurge";
        ok=val==1 && table->body[0]==var && var->next==g && !g->next &&
              (k==5 && hf_n==6 || k==9 && hf_n==2);
        for (j=0;j<hf_n && ok;j++) ok=HfDelete(j,p[j]);
        break;
      default: ok=HfRelease(k,p);
    }
  Free(h->idx);
  Free(h->src_link);
  Free(h);
  Free(cc);
  Free(file);
  if (d) HashRemDel(d,Fs->hash_table);
  HashTableDel(table);
  return ok;
}

U0 HashFrames()
{
  I64 k,mask=0;
  for (k=0;k<13;k++)
    if (HfTrace(k)) Bts(&mask,k);
  "Hash frames %X DONE\n",mask;
}

HashFrames;
