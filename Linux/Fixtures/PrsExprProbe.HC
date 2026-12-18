// Linked parser records from Terry A. Davis's Compiler/PrsExp.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import Bool PrsExpression(CCmpCtrl *cc,I64 *prec,Bool end_exp,CPrsStk *ps=NULL);
import U8 *COCCompile(CCmpCtrl *cc,I64 *size,CDbgInfo **dbg,I64 *type);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern Bool PrsExpression(CCmpCtrl *cc,I64 *prec,Bool end_exp,CPrsStk *ps=NULL);
extern U8 *COCCompile(CCmpCtrl *cc,I64 *size,CDbgInfo **dbg,I64 *type);
#endif

I64 PeValue(U8 *s,I64 val,I64 raw=RT_I64)
{
  CCmpCtrl *cc=CmpCtrlNew(s,CCF_DONT_FREE_BUF);
  I64 res=0,prec,size,ty;
  U8 *buf;
  COCInit(cc);
  Lex(cc);
  if (PrsExpression(cc,&prec,FALSE) && cc->token==';') {
    ICAdd(cc,IC_RETURN_VAL,0,NULL);
    ICAdd(cc,IC_RET,0,NULL);
    buf=COCCompile(cc,&size,NULL,&ty);
    if (buf && size && ty==raw && Call(buf)==val) res=1;
    Free(buf);
  }
  CmpCtrlDel(cc);
  return res;
}

I64 PeTree()
{
  CCmpCtrl *cc=CmpCtrlNew("3<4<=5;",CCF_DONT_FREE_BUF);
  CPrsStk *ps=CAlloc(sizeof(CPrsStk));
  CIntermediateCode *i;
  I64 res=0,prec;
  COCInit(cc);
  Lex(cc);
  if (PrsExpression(cc,&prec,TRUE,ps) && cc->token==';' && !ps->ptr && !ps->ptr2) res|=1;
  i=cc->coc.coc_head.next;
  if (i->ic_code==IC_IMM_I64 && i->ic_data==3 && i->next->ic_data==4) res|=2;
  i=i->next->next;
  if (i->ic_code==IC_LESS && i->ic_flags&ICF_PUSH_CMP && i->next->ic_code==IC_NOP1) res|=4;
  i=i->next->next;
  if (i->ic_code==IC_PUSH_CMP && i->next->ic_data==5) res|=8;
  i=i->next->next;
  if (i->ic_code==IC_LESS_EQU && i->ic_flags&ICF_POP_CMP && i->next->ic_code==IC_NOP1) res|=16;
  i=i->next->next;
  if (i->ic_code==IC_AND_AND && i->ic_flags&ICF_POP_CMP) res|=32;
  if (i->next->ic_code==IC_END_EXP && i->next->ic_flags&ICF_RES_NOT_USED) res|=64;
  if (cc->coc.coc_head.last==i->next && !cc->error_cnt) res|=128;
  COCDel(cc,&cc->coc);
  Free(ps);
  CmpCtrlDel(cc);
  return res;
}

U64 PeSweep()
{
  CCmpCtrl *cc;
  CIntermediateCode *i;
  U64 h=0xCBF29CE484222325;
  I64 j,k,prec,ty,size;
  U8 *s,*buf;
  static U8 *ops[12]={"+","-","*","/","%","&","|","^","<",">=","!=","=="};
  for (j=0;j<12;j++)
    for (k=0;k<12;k++) {
      s=MStrPrint("17%s3%s5;",ops[j],ops[k]);
      cc=CmpCtrlNew(s);
      COCInit(cc);
      Lex(cc);
      if (!PrsExpression(cc,&prec,FALSE)) throw('Compiler');
      h=(h^prec)*0x100000001B3;
      i=cc->coc.coc_head.next;
      while (i->ic_code) {
        h=(h^i->ic_code)*0x100000001B3;
        h=(h^i->ic_precedence)*0x100000001B3;
        h=(h^i->ic_flags)*0x100000001B3;
        h=(h^i->ic_data)*0x100000001B3;
        i=i->next;
      }
      ICAdd(cc,IC_RETURN_VAL,0,NULL);
      ICAdd(cc,IC_RET,0,NULL);
      buf=COCCompile(cc,&size,NULL,&ty);
      h=(h^Call(buf))*0x100000001B3;
      Free(buf);
      CmpCtrlDel(cc);
    }
  return h;
}

U0 PrsExprProbe()
{
  I64 res=PeTree;
  res|=PeValue("11*7-13;",64)<<8;
  res|=PeValue("2.5*4;",0x4024000000000000,RT_F64)<<9;
  res|=PeValue("~7;",-8)<<10;
  res|=PeValue("!(2-2);",1)<<11;
  res|=PeValue("3<4<=5;",1)<<12;
  res|=PeValue("sizeof(I64);",8)<<13;
  res|=PeValue("defined(I64);",1)<<14;
  res|=PeValue("((3+7)*11);",110)<<15;
  "Prs expr %X %X DONE\n",res,PeSweep;
}
PrsExprProbe;
