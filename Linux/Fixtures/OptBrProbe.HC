// Linked optimizer records from Terry A. Davis's Compiler/OptLib.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CIntermediateCode *OptBrZero(CCmpCtrl *cc,CIntermediateCode *i);
import CIntermediateCode *OptBrNotZero(CCmpCtrl *cc,CIntermediateCode *i);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CIntermediateCode *OptBrZero(CCmpCtrl *cc,CIntermediateCode *i);
extern CIntermediateCode *OptBrNotZero(CCmpCtrl *cc,CIntermediateCode *i);
#endif

CIntermediateCode *BrNode(CCmpCtrl *cc,I64 op,I64 arg=0,I64 flags=0)
{
  CIntermediateCode *i=ICAdd(cc,op,arg,cmp.internal_types[RT_I64],flags);
  MemSet(&i->t,0,sizeof(CICTreeLinks));
  i->arg1.type=MDF_REG+RT_I64;
  i->res.type=MDF_REG+RT_U8;
  return i;
}

CIntermediateCode *BrTest(CCmpCtrl *cc,CIntermediateCode *i,Bool nz)
{
  if (nz)
    return OptBrNotZero(cc,i);
  return OptBrZero(cc,i);
}

Bool BrCmp(CCmpCtrl *cc,I64 code,Bool nz,I64 want)
{
  CIntermediateCode *a,*b,*i,*op;
  Bool ok;
  COCInit(cc);
  a=BrNode(cc,IC_IMM_I64,4);
  b=BrNode(cc,IC_IMM_I64,9);
  op=BrNode(cc,code,,ICF_LOCK);
  op->t.arg1_tree=a;
  op->t.arg2_tree=b;
  op->t.arg1_class=a->ic_class;
  op->t.arg2_class=b->ic_class;
  i=BrNode(cc,IC_BR_ZERO+nz,33,ICF_PASS_TRACE);
  ok=BrTest(cc,i,nz)==i && i->ic_code==want && i->ic_data==33 &&
     i->ic_flags==(ICF_LOCK|ICF_PASS_TRACE) && i->last==b && b->next==i &&
     i->t.arg1_tree==a && i->t.arg2_tree==b && i->t.arg2_class==b->ic_class;
  COCDel(cc,&cc->coc);
  return ok;
}

Bool BrCall(CCmpCtrl *cc,I64 code,Bool nz,I64 want,Bool lock)
{
  CIntermediateCode *a,*end,*i;
  Bool ok;
  COCInit(cc);
  a=BrNode(cc,code);
  end=BrNode(cc,IC_CALL_END);
  i=BrNode(cc,IC_BR_ZERO+nz,77);
  ok=BrTest(cc,i,nz)==end && i->ic_code==IC_NOP1 && i->arg1.type==RT_I64 &&
     end->ic_code==IC_CALL_END2 && a->ic_data==77 && a->ic_code==want &&
     Bt(&a->ic_flags,ICf_LOCK)==lock;
  COCDel(cc,&cc->coc);
  return ok;
}

Bool BrLogic(CCmpCtrl *cc,I64 code,Bool nz,Bool first_nz)
{
  CIntermediateCode *a,*b,*i,*op,*x,*y;
  CCodeMisc *lb;
  Bool ok;
  COCInit(cc);
  a=BrNode(cc,IC_IMM_I64,4);
  x=BrNode(cc,IC_NOP1);
  b=BrNode(cc,IC_IMM_I64,9);
  y=BrNode(cc,IC_NOP1);
  op=BrNode(cc,code);
  op->t.arg1_tree=a;
  op->t.arg2_tree=b;
  op->t.arg1_class=a->ic_class;
  op->t.arg2_class=b->ic_class;
  i=BrNode(cc,IC_BR_ZERO+nz,33);
  ok=BrTest(cc,i,nz)==y && x->ic_code==IC_BR_ZERO+first_nz &&
     y->ic_code==IC_BR_ZERO+nz && x->t.arg1_tree==a && y->t.arg1_tree==b &&
     y->ic_data==33 && x->t.arg1_class==a->ic_class && y->next==i;
  if (first_nz==nz)
    ok=ok && i->ic_code==IC_NOP1 && x->ic_data==33 &&
       cc->coc.coc_next_misc==&cc->coc.coc_next_misc;
  else {
    lb=cc->coc.coc_next_misc;
    ok=ok && i->ic_code==IC_LABEL && i->ic_data==lb &&
       x->ic_data==lb && lb->type==CMT_LABEL;
  }
  COCDel(cc,&cc->coc);
  return ok;
}

U0 OptBrProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *a,*b,*i,*p,*q;
  I64 res=0,k,j,code,want;
  for (k=0;k<6;k++) {
    if (BrCmp(cc,IC_EQU_EQU+k,TRUE,IC_BR_EQU_EQU+k))
      res|=1<<k;
    if (BrCmp(cc,IC_EQU_EQU+k,FALSE,IC_BR_EQU_EQU+(k^1)))
      res|=0x40<<k;
  }
  if (BrCmp(cc,IC_AND,FALSE,IC_BR_AND_ZERO))
    res|=0x1000;
  if (BrCmp(cc,IC_AND,TRUE,IC_BR_AND_NOT_ZERO))
    res|=0x2000;
  cc->pass=2;
  if (BrCmp(cc,IC_MM_,FALSE,IC_BR_MM_ZERO))
    res|=0x4000;
  if (BrCmp(cc,IC_MM_,TRUE,IC_BR_MM_NOT_ZERO))
    res|=0x8000;
  for (k=0;k<2;k++) {
    if (BrCall(cc,IC_CARRY,k,IC_BR_NOT_CARRY-k,FALSE))
      res|=0x10000<<(k*8);
    for (j=0;j<7;j++) {
      code=IC_BT+j;
      want=IC_BR_NOT_BT-4*k+j;
      if (j>=4)
        want-=3;
      if (BrCall(cc,code,k,want,j>=4))
        res|=0x20000<<(k*8+j);
    }
  }
  if (BrLogic(cc,IC_AND_AND,FALSE,FALSE))
    res|=0x100000000;
  if (BrLogic(cc,IC_AND_AND,TRUE,FALSE))
    res|=0x200000000;
  if (BrLogic(cc,IC_OR_OR,FALSE,TRUE))
    res|=0x400000000;
  if (BrLogic(cc,IC_OR_OR,TRUE,TRUE))
    res|=0x800000000;
  COCInit(cc);
  a=BrNode(cc,IC_IMM_I64);
  b=BrNode(cc,IC_NOT,,ICF_LOCK);
  b->t.arg1_tree=a;
  i=BrNode(cc,IC_BR_ZERO,11);
  if (OptBrZero(cc,i)==i && i->ic_code==IC_BR_NOT_ZERO &&
      i->last==a && i->ic_flags==ICF_LOCK && i->t.arg1_tree==a)
    res|=0x1000000000;
  b=BrNode(cc,IC_MM_);
  b->ic_class=cmp.internal_types[RT_F64];
  i=BrNode(cc,IC_BR_NOT_ZERO,22);
  if (OptBrNotZero(cc,i)==i && i->ic_code==IC_BR_NOT_ZERO && i->last==b)
    res|=0x2000000000;
  b->ic_class=a->ic_class;
  cc->pass=1;
  if (OptBrNotZero(cc,i)==i && i->ic_code==IC_BR_NOT_ZERO && i->last==b)
    res|=0x4000000000;
  cc->pass=2;
  b->ic_flags=ICF_RES_TO_F64;
  if (OptBrNotZero(cc,i)==i && i->ic_code==IC_BR_NOT_ZERO && i->last==b)
    res|=0x8000000000;
  b=BrNode(cc,IC_LESS,,ICF_PUSH_CMP);
  i=BrNode(cc,IC_BR_NOT_ZERO,66);
  p=BrNode(cc,IC_PUSH_CMP);
  if (OptBrNotZero(cc,i)==i && i->ic_code==IC_BR_LESS2 && !i->ic_flags &&
      p->ic_code==IC_NOP1 && p->t.arg1_tree==i)
    res|=0x10000000000;
  b=BrNode(cc,IC_GREATER,,ICF_POP_CMP);
  b->t.arg1_tree=p;
  q=BrNode(cc,IC_BR_ZERO,88);
  if (OptBrZero(cc,q)==q && q->ic_code==IC_BR_LESS_EQU && !q->ic_flags &&
      q->t.arg1_tree==i)
    res|=0x20000000000;
  b=BrNode(cc,IC_ADD);
  p=BrNode(cc,IC_CALL_END);
  i=BrNode(cc,IC_BR_ZERO,99);
  if (OptBrZero(cc,i)==i && p->ic_code==IC_CALL_END && b->ic_code==IC_ADD)
    res|=0x40000000000;
  b=BrNode(cc,IC_EQU_EQU,,ICF_PUSH_CMP);
  i=BrNode(cc,IC_BR_NOT_ZERO,5);
  p=BrNode(cc,IC_PUSH_CMP);
  if (OptBrNotZero(cc,i)==i && i->ic_code==IC_BR_EQU_EQU &&
      i->ic_flags==ICF_PUSH_CMP && p->ic_code==IC_PUSH_CMP)
    res|=0x80000000000;
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  "Opt br %X DONE\n",res;
}
OptBrProbe;
