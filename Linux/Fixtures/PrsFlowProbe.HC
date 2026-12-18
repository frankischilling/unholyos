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

I64 PfBody(U8 *body,I64 a,I64 b,I64 c,I64 d,U64 *hash)
{
  I64 (*fn)(I64);
  CHashFun *f,*save=Fs->last_fun;
  CCmpCtrl *cc=CmpCtrlNew(MStrPrint("public I64 PfOne(I64 n){%s};",body));
  I64 res=0,i;
  U64 h=*hash;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  if (!PrsStmt(cc) && cc->token==TK_EOF && !cc->error_cnt) res|=1;
  f=HashFind("PfOne",cc->htc.glbl_hash_table,HTT_FUN);
  if (f && f->exe_addr && f->arg_cnt==1 && f->flags&0x8000 &&
        !(f->flags&1) && f->type&HTF_PUBLIC) res|=2;
  if (!cc->htc.fun && !cc->htc.local_var_lst && !cc->fun_lex_file &&
        Fs->last_fun==f && !cc->lb_leave && !cc->coc.coc_next) res|=4;
  Fs->last_fun=save;
  if (res&2) {
    fn=f->exe_addr;
    if ((*fn)(0)==a) res|=8;
    if ((*fn)(1)==b) res|=16;
    if ((*fn)(2)==c) res|=32;
    if ((*fn)(5)==d) res|=64;
    for (i=0;i<32;i++)
      h=(h^(*fn)(i))*0x100000001B3;
    if (f->member_lst_and_root->offset==16 && f->member_lst_and_root->use_cnt) res|=128;
    Free(f->exe_addr);
  }
  *hash=h;
  HashRemDel(f,cc->htc.glbl_hash_table);
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsFlowProbe()
{
  U64 h=0xCBF29CE484222325,res;
  res=PfBody("if (n<2) return n+3; else return n*2;",3,4,4,10,&h);
  res|=PfBody("I64 s=0; while (n>0) {s+=n; n--;} return s;",0,1,3,15,&h)<<8;
  res|=PfBody("I64 s=0; do {s+=2;} while (--n>0); return s;",2,2,4,10,&h)<<16;
  res|=PfBody("I64 j,s=0; for (j=0;j<n;j++) {if (j==4) break; s+=3;} return s;",0,3,6,12,&h)<<24;
  res|=PfBody("if (!n) goto done; n+=3; done: return 7*n;",0,28,35,56,&h)<<32;
  res|=PfBody("I64 j,s=1; for (j=0;j<n;j++,s+=2) s+=j; return s;",1,3,6,21,&h)<<40;
  res|=PfBody("I64 noreg x=n*2; if (x>4) {if (x<12) x++;} return x;",0,2,4,11,&h)<<48;
  "Prs flow %X %X DONE\n",res,h;
}
PrsFlowProbe;
