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

I64 PsRun(U8 *body,I64 a,I64 b,I64 c,I64 d,U64 *hash)
{
  CCmpCtrl *cc=CmpCtrlNew(MStrPrint("I64 PsFn(I64 n){I64 v=0;%s return v;};",body));
  CHashFun *f,*saved=Fs->last_fun;
  I64 res=0,i;
  I64 (*fn)(I64);
  U64 h=*hash;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  if (!PrsStmt(cc) && cc->token==TK_EOF && !cc->error_cnt) res|=1;
  f=HashFind("PsFn",cc->htc.glbl_hash_table,HTT_FUN);
  if (f && f->exe_addr && f->member_cnt==2 && f->flags&0x8000) res|=2;
  Fs->last_fun=saved;
  if (res&2) {
    fn=f->exe_addr;
    if ((*fn)(0)==a) res|=4;
    if ((*fn)(1)==b) res|=8;
    if ((*fn)(2)==c) res|=16;
    if ((*fn)(3)==d) res|=32;
    for (i=-24;i<40;i++)
      h=(h^(*fn)(i))*0x100000001B3;
    if ((*fn)(0)==a && (*fn)(3)==d) res|=64;
    Free(f->exe_addr);
  }
  *hash=h;
  if (!cc->warning_cnt && !cc->htc.fun) res|=128;
  HashRemDel(f,cc->htc.glbl_hash_table);
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsCasesProbe()
{
  U64 res,h=0xCBF29CE484222325;
  res=PsRun("switch(n){case 3...1: v=10; case: v+=2; break; case -2...-1: v=-1; break; default: v=99;}",
            99,12,12,12,&h);
  res|=PsRun("switch[n&3]{case 0: v=1; break; start: v+=2; case 1: v+=10; break;"
             "start: v+=3; case 2: v+=20; break; case 3: v+=30; break;"
             "end: v+=4; break; end: v+=5; break;}",1,17,34,44,&h)<<8;
  res|=PsRun("switch(n){case: v=8; break; case: v=9; break; case: v=10; break;}",8,9,10,0,&h)<<16;
  res|=PsRun("switch(n+20){case 20: v=4; break; case 22: v=8; break; default: v=6;}",
             4,6,8,6,&h)<<24;
  res|=PsRun("switch(n){case 0: case 2: v=2; break; start: v=1; case 1: v+=3; break;"
             "default: v+=4; break; end: v+=10; break;}",2,14,2,15,&h)<<32;
  res|=PsRun("switch(n){case 1: v++; case 2: v+=3; case 3: v+=7; break;}",0,11,10,7,&h)<<40;
  "Prs cases %X %X DONE\n",res,h;
}
PrsCasesProbe;
