// Linked statement parser from Terry A. Davis's Compiler/PrsStmt.HC.
#ifaot
import Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

I64 PgJit()
{
  CCmpCtrl *cc=CmpCtrlNew("public U8 pg_a[4]=\"ABC\"; I64 pg_x=4*5,pg_y=-3;"
           "extern I64 pg_f(I64 n); I64 pg_f(I64 n){return n+pg_x+pg_y;};",
           CCF_DONT_FREE_BUF);
  CHashTable *t=cc->htc.glbl_hash_table;
  CHashGlblVar *a,*x,*y;
  CHashFun *f,*save=Fs->last_fun;
  I64 (*fn)(I64);
  I64 res=0;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  while (cc->token!=TK_EOF)
    PrsStmt(cc);
  if (!cc->error_cnt) res|=1;
  a=HashFind("pg_a",t,HTT_GLBL_VAR);
  x=HashFind("pg_x",t,HTT_GLBL_VAR);
  y=HashFind("pg_y",t,HTT_GLBL_VAR);
  f=HashFind("pg_f",t,HTT_FUN);
  if (a->type&HTF_PUBLIC && a->size==4 && a->flags&32 && a->dim.total_cnt==4) res|=2;
  if (!StrCmp(a->data_addr,"ABC") && a->var_class==cmp.internal_types[RT_U8]) res|=4;
  if (x->size==8 && *x->data_addr(I64 *)==20 && !(x->type&HTF_PUBLIC)) res|=8;
  if (*y->data_addr(I64 *)==-3 && y->var_class==x->var_class) res|=16;
  if (f && f->exe_addr && f->arg_cnt==1 && !(f->flags&1)) res|=32;
  if (res&32) {
    fn=f->exe_addr;
    if ((*fn)(4)==21) res|=64;
    *x->data_addr(I64 *)=42;
    if ((*fn)(3)==42) res|=128;
  }
  Fs->last_fun=save;
  if (res&32) Free(f->exe_addr);
  HashRemDel(f,t);
  HashRemDel(y,t);
  HashRemDel(x,t);
  HashRemDel(a,t);
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

I64 PgAot()
{
  CCmpCtrl *cc=CmpCtrlNew("U8 pg_bytes[6]=\"ABCDE\"; U16 pg_word=0x1234; I64 pg_q=42;"
      "import I64 PgImport(I64 x); _import _PG_NAME U8 *pg_ptr;"
      "public I64 PgAdd(I64 a){return a+5;};",CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=cc->aotc=CAlloc(sizeof(CAOTCtrl));
  CHashTable *t=cc->htc.glbl_hash_table;
  CHashGlblVar *b,*w,*q,*p;
  CHashFun *f,*g;
  CAOTBinBlk *first=ctrl->bin=CAlloc(sizeof(CAOTBinBlk)),*next;
  I64 res=0,n=AOT_BIN_BLK_SIZE;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  cc->flags|=CCF_AOT_COMPILE;
  Btr(&cc->opts,OPTf_GLBLS_ON_DATA_HEAP);
  ctrl->rip=n-3;
  Lex(cc);
  while (cc->token!=TK_EOF)
    PrsStmt(cc);
  if (!cc->error_cnt) res|=1;
  b=HashFind("pg_bytes",t,HTT_GLBL_VAR);
  w=HashFind("pg_word",t,HTT_GLBL_VAR);
  q=HashFind("pg_q",t,HTT_GLBL_VAR);
  p=HashFind("pg_ptr",t,HTT_GLBL_VAR);
  f=HashFind("PgImport",t,HTT_FUN);
  g=HashFind("PgAdd",t,HTT_FUN);
  next=first->next;
  if (b->data_addr_rip==n-3 && w->data_addr_rip==n+4 && q->data_addr_rip==n+8) res|=2;
  if (first->body[n-3]=='A' && first->body[n-2]=='B' && first->body[n-1]=='C') res|=4;
  if (next && next->body[0]=='D' && next->body[1]=='E' && !next->body[2]) res|=8;
  if (next->body[4]==0x34 && next->body[5]==0x12 && next->body[8]==42) res|=16;
  if (p->type&HTF_IMPORT && p->flags&2 && !StrCmp(p->import_name,"_PG_NAME")) res|=32;
  if (f->type&HTF_IMPORT && f->flags&1 && !StrCmp(f->import_name,"PgImport")) res|=64;
  if (g->exe_addr==n+16 && g->type&HTF_PUBLIC && g->type&HTF_EXPORT && g->type&HTF_RESOLVE) res|=128;
  if (ctrl->rip>n+16 && !(ctrl->rip&7) && ctrl->num_bin_U8s==ctrl->rip) res|=256;
  if (next->body[16]==0x55 && next->body[17]==0x48) res|=512;
  if (!ctrl->abss && !ctrl->heap_glbls && !cc->htc.fun) res|=1024;
  if (q->type&HTF_EXPORT && q->size==8 && *q->data_addr(I64 *)==42) res|=2048;
  HashRemDel(g,t);
  HashRemDel(f,t);
  HashRemDel(p,t);
  HashRemDel(q,t);
  HashRemDel(w,t);
  HashRemDel(b,t);
  LinkedLstDel(ctrl->bin);
  Free(ctrl);
  cc->aotc=NULL;
  cc->flags&=~CCF_AOT_COMPILE;
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsGlblProbe()
{
  Bool old=Silent(TRUE);
  I64 res=PgJit;
  res|=PgAot<<8;
  Silent(old);
  "Prs glbl %X DONE\n",res;
}
PrsGlblProbe;
