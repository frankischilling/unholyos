// Linked statement parser from Terry A. Davis's Compiler/PrsStmt.HC.
#ifaot
import Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
import U0 PrsStreamBlk(CCmpCtrl *cc);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
extern U0 PrsStreamBlk(CCmpCtrl *cc);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

I64 PguardTry()
{
  CCmpCtrl *cc=CmpCtrlNew("I64 PguardOne(I64 n){I64 v=10;"
      "try {if (n==1) return 41; if (n==2) throw('Guard',TRUE); v+=3;}"
      "catch {if (Fs->except_ch=='Guard') v=55; Fs->catch_except=TRUE;} return v;};",
      CCF_DONT_FREE_BUF);
  CHashFun *f,*saved=Fs->last_fun;
  CExcept *frame=Fs->last_except;
  I64 res=0;
  I64 (*fn)(I64);
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  if (!PrsStmt(cc) && cc->token==TK_EOF && !cc->error_cnt) res|=1;
  f=HashFind("PguardOne",cc->htc.glbl_hash_table,HTT_FUN);
  Fs->last_fun=saved;
  if (f && f->exe_addr && f->arg_cnt==1 && !(f->flags&1)) {
    fn=f->exe_addr;
    if ((*fn)(0)==13) res|=2;
    if (frame==Fs->last_except) res|=4;
    if ((*fn)(1)==41) res|=8;
    if (frame==Fs->last_except) res|=16;
    if ((*fn)(2)==55) res|=32;
    if (frame==Fs->last_except) res|=64;
    if ((*fn)(3)==13) res|=128;
    Free(f->exe_addr);
  }
  HashRemDel(f,cc->htc.glbl_hash_table);
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

I64 PguardStatic()
{
  CCmpCtrl *cc=CmpCtrlNew("I64 PguardTwo(I64 n){static I64 count=10;"
          "I64 unused; no_warn unused; count+=n; return count;};",CCF_DONT_FREE_BUF);
  CHashFun *f,*saved=Fs->last_fun;
  CMemberLst *m;
  I64 res=0;
  I64 (*fn)(I64);
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  if (!PrsStmt(cc) && cc->token==TK_EOF && !cc->error_cnt) res|=1;
  f=HashFind("PguardTwo",cc->htc.glbl_hash_table,HTT_FUN);
  Fs->last_fun=saved;
  if (f && f->exe_addr && f->member_cnt==3 && !(f->flags&1)) {
    m=f->member_lst_and_root->next;
    if (m->flags&64 && *m->static_data(I64 *)==10) res|=2;
    if (m->next->flags&32 && !StrCmp(m->next->str,"unused")) res|=4;
    fn=f->exe_addr;
    if ((*fn)(2)==12 && (*fn)(7)==19) res|=8;
    if ((*fn)(-1)==18 && *m->static_data(I64 *)==18) res|=16;
    if (!cc->warning_cnt) res|=32;
    Free(m->static_data);
    m->static_data=NULL;
    Free(f->exe_addr);
  }
  HashRemDel(f,cc->htc.glbl_hash_table);
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

I64 PguardStream()
{
  CCmpCtrl *cc=CmpCtrlNew("{StreamPrint(\"6*7\");};{ };",CCF_DONT_FREE_BUF);
  CHashTable *table=cc->htc.glbl_hash_table;
  I64 res=0;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  PrsStreamBlk(cc);
  if (cc->token==TK_I64 && cc->cur_i64==6) res|=1;
  if (LexExpressionI64(cc)==42 && cc->token==';') res|=2;
  if (!cc->htc.next && cc->htc.glbl_hash_table==table && !cc->coc.coc_next) res|=4;
  Lex(cc);
  PrsStreamBlk(cc);
  if (cc->token==';' && Lex(cc)==TK_EOF) res|=8;
  if (cc->next_stream_blk==&cc->next_stream_blk && cc->last_stream_blk==cc->next_stream_blk) res|=16;
  if (!cc->error_cnt && !cc->warning_cnt) res|=32;
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsGuardProbe()
{
  I64 res=PguardStream<<14;
  res|=PguardStatic<<8;
  res|=PguardTry;
  "Prs guard %X DONE\n",res;
}
PrsGuardProbe;
