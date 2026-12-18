// Linked optimizer records from Terry A. Davis's Compiler/OptPass012.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
import CIntermediateCode *OptPass012(CCmpCtrl *cc);
import U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
import U0 OptPass4(CCmpCtrl *cc,COptReg *regs,I64 *_type);
import U0 OptPass5(CCmpCtrl *cc);
import U0 OptPass6(CCmpCtrl *cc);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
extern CIntermediateCode *OptPass012(CCmpCtrl *cc);
extern U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
extern U0 OptPass4(CCmpCtrl *cc,COptReg *regs,I64 *_type);
extern U0 OptPass5(CCmpCtrl *cc);
extern U0 OptPass6(CCmpCtrl *cc);
#endif

CIntermediateCode *FlowNode(CCmpCtrl *cc,I64 op,I64 val=0,I64 raw=RT_I64,I64 flags=0)
{
  CIntermediateCode *i=ICAdd(cc,op,val,cmp.internal_types[raw],flags);
  i->ic_class2=i->ic_class;
  return i;
}

I64 FlowCall(CCmpCtrl *cc,I64 op,I64 lit,I64 val,I64 want,I64 expected)
{
  I64 res=0;
  CIntermediateCode *a,*b,*i,*e;
  COCInit(cc);
  a=FlowNode(cc,IC_CALL_START);
  if (lit==IC_IMM_F64)
    b=FlowNode(cc,lit,val,RT_F64);
  else
    b=FlowNode(cc,lit,val);
  i=FlowNode(cc,op);
  e=FlowNode(cc,IC_CALL_END,,,ICF_LOCK);
  OptPass012(cc);
  if (op==IC_BSF || op==IC_BSR) i=b;
  if (i->ic_code==want && i->ic_data==expected) res|=1;
  if (a->ic_code==IC_NOP1 && e->ic_code==IC_NOP1 && i->ic_flags&ICF_LOCK) res|=2;
  COCDel(cc,&cc->coc);
  return res;
}

I64 FlowFold(CCmpCtrl *cc)
{
  I64 res=0,j;
  CIntermediateCode *a,*b,*c,*i;
  CCodeMisc *lb,*fwd,*end;
  for (j=0;j<3;j++) {
    COCInit(cc);
    FlowNode(cc,IC_RBP);
    b=FlowNode(cc,IC_IMM_I64,32);
    i=FlowNode(cc,IC_MUL_EQU+j);
    OptPass012(cc);
    if (j==2) {
      if (i->ic_code==IC_AND_EQU && b->ic_data==31) res|=4;
    } else if (i->ic_code==IC_SHL_EQU+j && b->ic_data==5) res|=1<<j;
    COCDel(cc,&cc->coc);
  }
  COCInit(cc);
  FlowNode(cc,IC_RBP);
  b=FlowNode(cc,IC__MM,,,ICF_LOCK);
  FlowNode(cc,IC_IMM_I64,8);
  i=FlowNode(cc,IC_ASSIGN);
  OptPass012(cc);
  if (i->ic_code==IC_ASSIGN_MM && i->t.class2==b->ic_class) res|=8;
  if (b->ic_code==IC_NOP1 && i->ic_flags&ICF_LOCK) res|=16;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  FlowNode(cc,IC_RBP);
  b=FlowNode(cc,IC__PP);
  i=FlowNode(cc,IC_DEREF);
  OptPass012(cc);
  if (i->ic_code==IC_DEREF_PP && b->ic_code==IC_NOP1) res|=32;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  a=FlowNode(cc,IC_CALL_START);
  b=FlowNode(cc,IC_FS);
  FlowNode(cc,IC_CALL_END);
  FlowNode(cc,IC_IMM_I64,72);
  FlowNode(cc,IC_ADD);
  i=FlowNode(cc,IC_DEREF,,RT_U16);
  OptPass012(cc);
  if (b->ic_code==IC_MOV_FS && b->ic_data==72 && b->ic_class==i->ic_class) res|=64;
  if (a->ic_code==IC_NOP1 && b->next->ic_code==IC_NOP1 && i->ic_code==IC_NOP1) res|=128;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  a=FlowNode(cc,IC_RBP,,RT_U64);
  b=FlowNode(cc,IC_IMM_I64,16);
  i=FlowNode(cc,IC_MOD);
  OptPass012(cc);
  if (i->ic_code==IC_AND && b->ic_data==15 && i->t.arg1_tree==a) res|=256;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  a=FlowNode(cc,IC_RBP,,RT_U64);
  b=FlowNode(cc,IC_IMM_I64,16);
  c=FlowNode(cc,IC_LESS);
  i=FlowNode(cc,IC_BR_ZERO,34);
  OptPass012(cc);
  if (i->ic_code==IC_BR_GREATER_EQU && i->ic_flags&ICF_USE_UNSIGNED) res|=512;
  if (i->t.arg1_tree==a && i->t.arg2_tree==b && b->next==i) res|=1024;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_LABEL);
  fwd=lb->fwd=COCMiscNew(cc,CMT_LABEL);
  end=fwd->fwd=COCMiscNew(cc,CMT_LABEL);
  a=FlowNode(cc,IC_ADD_RSP,32);
  b=FlowNode(cc,IC_ADD_RSP,-8);
  c=FlowNode(cc,IC_JMP,end,,ICF_LOCK);
  i=FlowNode(cc,IC_LABEL,lb);
  OptPass012(cc);
  if (a->ic_code==IC_NOP1 && b->ic_data==24) res|=2048;
  if (c->ic_code==IC_NOP1 && i->ic_flags&ICF_LOCK) res|=4096;
  if (lb->fwd==end && fwd->fwd==end) res|=8192;
  COCDel(cc,&cc->coc);
  return res;
}

I64 FlowFrame(CCmpCtrl *cc)
{
  COptReg r[16];
  I64 res=0,ty;
  CIntermediateCode *a,*b,*i,*e;
  CHashFun *f=CAlloc(sizeof(CHashFun));
  f->size=64;
  cc->htc.fun=f;
  COCInit(cc);
  FlowNode(cc,IC_RBP);
  FlowNode(cc,IC_IMM_I64,-32);
  FlowNode(cc,IC_ADD);
  a=FlowNode(cc,IC_DEREF);
  b=FlowNode(cc,IC_IMM_I64,7);
  i=FlowNode(cc,IC_MUL);
  FlowNode(cc,IC_END_EXP,,,ICF_RES_NOT_USED);
  e=FlowNode(cc,IC_LEAVE);
  cc->pass=1;
  OptPass012(cc);
  if (i->t.arg1_tree==a && i->t.arg2_tree==b) res|=1;
  cc->pass=2;
  OptPass012(cc);
  if (e->ic_data==-64 && !cc->ps->ptr) res|=2;
  cc->htc.fun=NULL;
  Free(f);
  cc->pass=3;
  OptPass3(cc,r);
  if (a->ic_code==IC_MOV && a->arg1.reg==5 && a->arg1.disp==-32) res|=4;
  cc->pass=4;
  OptPass4(cc,r,&ty);
  if (i->arg1.type==MDF_DISP+RT_I64 && i->arg1.disp==-32) res|=8;
  if (i->arg2.type==MDF_IMM+RT_I64 && i->arg2.disp==7) res|=16;
  cc->pass=5;
  OptPass5(cc);
  if (!cc->ps->ptr && i->ic_flags&ICF_RES_NOT_USED) res|=32;
  cc->pass=6;
  OptPass6(cc);
  if (cc->coc.coc_head.next==i && i->next==e) res|=64;
  if (i->ic_flags&ICF_USE_INT && i->res.type==RT_I64) res|=128;
  COCDel(cc,&cc->coc);
  return res;
}

U0 OptFlowProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  I64 res;
  cc->pass=2;
  res=FlowCall(cc,IC_TO_F64,IC_IMM_I64,17,IC_IMM_F64,0x4031000000000000);
  res|=FlowCall(cc,IC_TO_I64,IC_IMM_F64,0xBFFC000000000000,IC_IMM_I64,-1)<<2;
  res|=FlowCall(cc,IC_TO_BOOL,IC_IMM_F64,I64_MIN,IC_IMM_I64,1)<<4;
  res|=FlowCall(cc,IC_BSF,IC_IMM_I64,0xA0,IC_IMM_I64,5)<<6;
  res|=FlowCall(cc,IC_BSR,IC_IMM_I64,0xA0,IC_IMM_I64,7)<<8;
  res|=FlowFold(cc)<<10;
  res|=FlowFrame(cc)<<24;
  CmpCtrlDel(cc);
  "Opt flow %X DONE\n",res;
}
OptFlowProbe;
