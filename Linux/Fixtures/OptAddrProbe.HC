// Linked optimizer records from Terry A. Davis's Compiler/OptPass4.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
import U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
import Bool OptIC4(CIntermediateCode *i);
import U0 OptPass4(CCmpCtrl *cc,COptReg *regs,I64 *_type);
import U0 OptPass5(CCmpCtrl *cc);
import U0 OptPass6(CCmpCtrl *cc);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
extern U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
extern Bool OptIC4(CIntermediateCode *i);
extern U0 OptPass4(CCmpCtrl *cc,COptReg *regs,I64 *_type);
extern U0 OptPass5(CCmpCtrl *cc);
extern U0 OptPass6(CCmpCtrl *cc);
#endif

CIntermediateCode *AddrNode(CCmpCtrl *cc,I64 op,I64 val=0,I64 flags=0)
{
  CIntermediateCode *i=ICAdd(cc,op,val,cmp.internal_types[RT_I64],flags);
  MemSet(&i->arg1,0,3*sizeof(CICArg)+1);
  i->t.arg1_class=i->t.arg2_class=i->ic_class;
  i->t.arg1_tree=i->last->last;
  i->t.arg2_tree=i->last;
  i->arg1_type_pointed_to=RT_U16;
  return i;
}

I64 AddrFold(CCmpCtrl *cc)
{
  CIntermediateCode *a,*b,*i;
  I64 res=0;
  COCInit(cc);
  a=AddrNode(cc,IC_REG,0,ICF_LOCK|ICF_USE_F64);
  a->arg1.type=MDF_REG+RT_I64;
  a->arg1.reg=6;
  a->res.type=MDF_STK+RT_I64;
  b=AddrNode(cc,IC_ADD_CONST,-17);
  b->arg1.type=b->res.type=MDF_STK+RT_I64;
  if (OptIC4(b) && b->ic_code==IC_LEA && b->ic_flags==ICF_LOCK) res|=1;
  if (b->arg1.type==MDF_DISP+RT_I64 && b->arg1.reg==6 && b->arg1.disp==-17) res|=2;
  if (b==cc->coc.coc_head.next && !OptIC4(b)) res|=4;
  i=AddrNode(cc,IC_DEREF);
  i->arg1.type=MDF_STK+RT_I64;
  if (OptIC4(i) && i->ic_code==IC_MOV && i->arg1.type==MDF_DISP+RT_U16) res|=8;
  if (i->arg1.disp==-17 && i->arg1.reg==6 && i->ic_flags==ICF_LOCK) res|=16;
  a=AddrNode(cc,IC_SHL_CONST,2);
  a->arg1.type=MDF_REG+RT_I64;
  a->arg1.reg=4;
  a->res.type=MDF_STK+RT_I64;
  b=AddrNode(cc,IC_ADD_CONST,I32_MIN);
  b->arg1.type=MDF_STK+RT_I64;
  if (!OptIC4(b)) res|=32;
  a->arg1.reg=11;
  if (OptIC4(b) && b->arg1.type==MDF_SIB+RT_I64 && b->arg1.reg==0x8B20) res|=64;
  if (b->arg1.disp==I32_MIN && b->last==i && i->next==b) res|=128;
  a=AddrNode(cc,IC_ADD_CONST,23);
  a->arg1.type=MDF_REG+RT_I64;
  a->arg1.reg=12;
  a->res.type=MDF_STK+RT_I64;
  i=AddrNode(cc,IC_DEREF);
  i->arg1.type=MDF_STK+RT_I64;
  if (!OptIC4(i)) res|=256;
  a->arg1.reg=10;
  if (OptIC4(i) && a->ic_code==IC_NOP2 && a->ic_data==-1) res|=512;
  if (i->arg1.reg==10 && i->arg1.disp==23 && i->arg1.type==MDF_DISP+RT_U16) res|=1024;
  i->ic_code=IC_DEREF;
  i->arg1.type=MDF_REG+RT_I64;
  if (OptIC4(i) && !i->arg1.disp && i->ic_code==IC_MOV) res|=2048;
  a=AddrNode(cc,IC_REG,0,ICF_RES_TO_INT);
  a->res.type=MDF_STK+RT_I64;
  a->arg1.type=MDF_REG+RT_F64;
  a->arg1.reg=3;
  b=AddrNode(cc,IC_MOV,0,ICF_RES_TO_F64);
  b->arg1.type=MDF_IMM+RT_I64;
  b->arg1.disp=-4;
  b->res.type=MDF_STK+RT_I64;
  i=AddrNode(cc,IC_SUB);
  i->arg1.type=i->arg2.type=MDF_STK+RT_I64;
  if (OptIC4(i) && i->arg2.disp(F64)==-4.0 && b->ic_code==IC_NOP2) res|=4096;
  if (OptIC4(i) && i->arg1.reg==3 && a->ic_code==IC_NOP2) res|=8192;
  if (i->ic_flags==ICF_ARG1_TO_INT && !OptIC4(i)) res|=16384;
  if (i->arg1.type==MDF_REG+RT_I64 && i->arg2.type==MDF_IMM+RT_I64) res|=32768;
  COCDel(cc,&cc->coc);
  return res;
}

I64 AddrPass(CCmpCtrl *cc,COptReg *r)
{
  I64 res=0,ty=0;
  CIntermediateCode *a,*b,*i,*j,*k,*p,*q,*s,*t,*u,*v,*x,*y,*z;
  CCodeMisc *lb,*fwd;
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_LABEL);
  fwd=lb->fwd=COCMiscNew(cc,CMT_LABEL);
  fwd->use_cnt=3;
  a=AddrNode(cc,IC_MOV);
  a->arg1.type=MDF_DISP+RT_I64;
  a->arg1.reg=5;
  a->arg1.disp=-24;
  a->res.type=MDF_STK+RT_I64;
  b=AddrNode(cc,IC_END_EXP,0,ICF_RES_NOT_USED);
  AddrNode(cc,IC_IMM_I64,0x2055);
  i=AddrNode(cc,IC_DEREF);
  AddrNode(cc,IC_END_EXP);
  j=AddrNode(cc,IC_LEA);
  j->arg1.type=MDF_DISP+RT_I64;
  j->arg1.reg=5;
  j->arg1.disp=-24;
  k=AddrNode(cc,IC__PP);
  k->arg1.type=MDF_STK+RT_I32;
  AddrNode(cc,IC_END_EXP);
  p=AddrNode(cc,IC_REG);
  p->arg1.reg=11;
  q=AddrNode(cc,IC_REG);
  q->arg1.reg=4;
  s=AddrNode(cc,IC_ADD);
  s->arg2.type=MDF_STK+RT_U32;
  AddrNode(cc,IC_END_EXP);
  t=AddrNode(cc,IC_LEA);
  t->arg1.type=MDF_DISP+RT_I64;
  t->arg1.reg=5;
  t->arg1.disp=-72;
  AddrNode(cc,IC_IMM_I64,15);
  u=AddrNode(cc,IC_ASSIGN);
  u->arg1.type=MDF_STK+RT_U8;
  u->res.type=MDF_STK+RT_I64;
  v=AddrNode(cc,IC_END_EXP);
  v->arg2.type=MDF_STK+RT_I64;
  x=AddrNode(cc,IC_JMP,lb);
  AddrNode(cc,IC_IMM_I64,100);
  AddrNode(cc,IC_SUB_CALL,lb);
  y=AddrNode(cc,IC_LABEL,fwd);
  AddrNode(cc,IC_BR_CARRY,lb,ICF_PUSH_CMP);
  z=AddrNode(cc,IC_IMM_F64,0x3FF0000000000000);
  z->ic_class=cmp.internal_types[RT_F64];
  AddrNode(cc,IC_RETURN_VAL)->ic_class=NULL;
  r[7].offset=-24;
  cc->pass=4;
  OptPass4(cc,r,&ty);
  if (a->arg1.type==MDF_REG+RT_I64 && a->arg1.reg==7 && !a->arg1.disp) res|=1;
  if (a->res.type==RT_I64 && a->ic_flags==ICF_RES_NOT_USED) res|=2;
  if (i->ic_code==IC_MOV && i->arg1.type==MDF_RIP_DISP32+RT_U16 && i->last==b) res|=4;
  if (i->arg1.reg==16 && i->arg1.disp==0x2055) res|=8;
  if (j->ic_code==IC_NOP2 && k->arg1.reg==7 && k->ic_flags&ICF_BY_VAL) res|=16;
  if (s->ic_code==IC_LEA && s->arg1.type==MDF_SIB+RT_I64 && s->arg1.reg==0xB04) res|=32;
  if (s->last==p && p->ic_code==IC_NOP2 && s->arg2.type==RT_U32) res|=64;
  if (u->ic_flags&ICF_BY_VAL && u->arg1.type==MDF_DISP+RT_U8 && t->ic_code==IC_NOP2) res|=128;
  if (u->res.type==u->arg1.type && u->res.disp==-72 && u->res.reg==5) res|=256;
  if (v->arg2.type==u->res.type && v->arg2.disp==-72 && v->arg2.reg==5) res|=512;
  if (x->next==y && y->last==x && fwd->use_cnt==2) res|=1024;
  if (!lb->fwd && lb->flags&CMF_POP_CMP) res|=2048;
  if (z->ic_code==IC_MOV && z->arg1.disp(F64)==1.0 && z->arg1_type_pointed_to==RT_F64)
    res|=4096;
  if (ty==RT_F64 && z->next->ic_class==cmp.internal_types[RT_I64]) res|=8192;
  if (!cc->ps->ptr && !cc->ps->ptr2) res|=16384;
  if (k->arg1.type==MDF_REG+RT_I32 && !k->arg1.disp) res|=32768;
  COCDel(cc,&cc->coc);
  return res;
}

I64 AddrChain(CCmpCtrl *cc,COptReg *r)
{
  CIntermediateCode *a,*b,*i;
  I64 res=0,ty;
  COCInit(cc);
  AddrNode(cc,IC_RBP);
  AddrNode(cc,IC_IMM_I64,-32);
  AddrNode(cc,IC_ADD);
  a=AddrNode(cc,IC_DEREF);
  b=AddrNode(cc,IC_IMM_I64,7);
  i=AddrNode(cc,IC_MUL);
  AddrNode(cc,IC_END_EXP,0,ICF_RES_NOT_USED);
  AddrNode(cc,IC_LEAVE);
  cc->pass=3;
  OptPass3(cc,r);
  if (a->ic_code==IC_MOV && a->arg1.reg==5 && a->arg1.disp==-32) res|=1;
  cc->pass=4;
  OptPass4(cc,r,&ty);
  if (i->arg1.type==MDF_DISP+RT_I64 && i->arg1.disp==-32) res|=2;
  if (i->arg2.type==MDF_IMM+RT_I64 && i->arg2.disp==7) res|=4;
  if (a->ic_code==IC_NOP2 && b->ic_code==IC_NOP2 && ty==RT_I64) res|=8;
  cc->pass=5;
  OptPass5(cc);
  if (!cc->ps->ptr && i->ic_flags&ICF_RES_NOT_USED) res|=16;
  cc->pass=6;
  OptPass6(cc);
  if (cc->coc.coc_head.next==i && i->next->ic_code==IC_LEAVE) res|=32;
  if (i->ic_flags&ICF_USE_INT && i->res.type==RT_I64) res|=64;
  if (!cc->ps->ptr && !cc->ps->ptr2) res|=128;
  COCDel(cc,&cc->coc);
  return res;
}

U0 OptAddrProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  COptReg r[16];
  I64 res;
  cc->ps=CAlloc(sizeof(CPrsStk));
  MemSet(r,0,sizeof(r));
  res=AddrFold(cc);
  res|=AddrPass(cc,r)<<16;
  res|=AddrChain(cc,r)<<32;
  CmpCtrlDel(cc);
  "Opt addr %X DONE\n",res;
}
OptAddrProbe;
