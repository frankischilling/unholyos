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

I64 PiAsm()
{
  CCmpCtrl *cc=CmpCtrlNew("I64 PiChange(I64 n){I64 noreg x=n;"
      "asm {ADD U64 &x[RBP],6} SHL U64 &x[RBP],1; return x;};",CCF_DONT_FREE_BUF);
  CHashFun *f,*saved=Fs->last_fun;
  I64 (*fn)(I64);
  I64 res=0;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  if (!PrsStmt(cc) && cc->token==TK_EOF) res|=1;
  f=HashFind("PiChange",cc->htc.glbl_hash_table,HTT_FUN);
  Fs->last_fun=saved;
  if (f && f->exe_addr && !(f->flags&1)) {
    fn=f->exe_addr;
    if ((*fn)(15)==42) res|=2;
    if ((*fn)(-7)==-2) res|=4;
    if ((*fn)(-6)==0) res|=8;
    if ((*fn)(0x8000000000000001)==14) res|=16;
    Free(f->exe_addr);
  }
  if (!cc->htc.fun && !cc->htc.local_var_lst && !cc->coc.coc_next) res|=32;
  if (!cc->aot_depth && !cc->aot && !cc->aotc) res|=64;
  if (!cc->error_cnt && !cc->warning_cnt) res|=128;
  HashRemDel(f,cc->htc.glbl_hash_table);
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

I64 PiReject(U8 *src,I64 tok)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  I64 res=0;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  try {
    PrsStmt(cc);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1) res|=1;
    if (cc->token==tok && !cc->coc.coc_next) res|=2;
    Fs->catch_except=TRUE;
  }
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsInlineProbe()
{
  Bool old=Silent(TRUE);
  I64 res=PiAsm;
  res|=PiReject("switch (1){case 5:break;case 4...6:break;} 7;",TK_I64)<<8;
  res|=PiReject("switch (1){case 0:break;case 65535:break;} 8;",TK_I64)<<10;
  res|=PiReject("break;",';')<<12;
  res|=PiReject("return 1;",TK_IDENT)<<14;
  Silent(old);
  "Prs inline %X DONE\n",res;
}
PrsInlineProbe;
