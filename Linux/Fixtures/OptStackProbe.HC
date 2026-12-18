// Linked optimizer records from Terry A. Davis's OptPass5.HC and OptPass6.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import U0 OptPass5(CCmpCtrl *cc);
import Bool OptIC6(CIntermediateCode *i);
import U0 OptPass6Lag(CCmpCtrl *cc,CPrsStk *ps,CIntermediateCode *i,I64 *sp,I64 size,I64 *mask);
import U0 OptPass6(CCmpCtrl *cc);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 OptPass5(CCmpCtrl *cc);
extern Bool OptIC6(CIntermediateCode *i);
extern U0 OptPass6Lag(CCmpCtrl *cc,CPrsStk *ps,CIntermediateCode *i,I64 *sp,I64 size,I64 *mask);
extern U0 OptPass6(CCmpCtrl *cc);
#endif

CIntermediateCode *PassNode(CCmpCtrl *cc,I64 op,I64 flags=0,I64 val=0)
{
  CIntermediateCode *i=ICAdd(cc,op,val,NULL,flags);
  MemSet(&i->arg1,0,3*sizeof(CICArg)+1);
  return i;
}

I64 PassFive(CCmpCtrl *cc)
{
  CIntermediateCode *a,*b,*i,*d,*e,*f,*x,*y,*z;
  I64 res=0;
  COCInit(cc);
  a=PassNode(cc,IC_MOV,ICF_RES_TO_F64|ICF_LOCK);
  a->arg1.type=MDF_IMM+RT_U64;
  a->arg1.disp=-1;
  a->arg1_type_pointed_to=RT_I8;
  a->res.type=MDF_STK+RT_I64;
  b=PassNode(cc,IC_REG,ICF_RES_TO_INT|ICF_USE_UNSIGNED);
  b->arg1.type=MDF_REG+RT_F64;
  b->arg1.reg=7;
  b->res.type=MDF_STK+RT_I32;
  i=PassNode(cc,IC_ADD);
  i->arg1.type=i->arg2.type=MDF_STK+RT_I64;
  i->arg1_type_pointed_to=RT_I32;
  i->res.type=MDF_STK+RT_I64;
  d=PassNode(cc,IC_MOV,ICF_RES_TO_INT);
  d->arg1.type=MDF_IMM+RT_F64;
  d->arg1.disp(F64)=-7.75;
  d->res.type=MDF_STK+RT_I64;
  e=PassNode(cc,IC_SUB);
  e->arg1.type=e->arg2.type=MDF_STK+RT_I64;
  f=PassNode(cc,IC_REG,ICF_RES_TO_F64);
  f->arg1.type=MDF_DISP+RT_U8;
  f->arg1.reg=6;
  f->arg1.disp=-31;
  f->res.type=MDF_STK+RT_I64;
  x=PassNode(cc,IC_MOV,ICF_RES_TO_F64);
  x->arg1.type=MDF_IMM+RT_U64;
  x->arg1.disp=-9;
  x->res.type=MDF_STK+RT_I64;
  y=PassNode(cc,IC_ADD,ICF_RES_NOT_USED);
  y->arg1.type=y->arg2.type=y->res.type=MDF_STK+RT_I64;
  PassNode(cc,IC_PUSH_REGS,0,0x18011);
  PassNode(cc,IC_POP_REGS,0,1);
  PassNode(cc,IC_ADD_RSP,0,16);
  z=PassNode(cc,IC_IMM_I64);
  z->res.type=MDF_STK+RT_I64;
  cc->pass=5;
  OptPass5(cc);
  if (a->ic_code==IC_NOP2 && b->ic_code==IC_NOP2 && a->ic_data==1) res|=1;
  if (i->arg1.type==MDF_IMM+RT_I64 && i->arg1_type_pointed_to==RT_I32) res|=2;
  if (i->arg1.disp==0xBFF0000000000000) res|=4;
  if (i->arg2.type==MDF_REG+RT_I32 && i->arg2.reg==7) res|=8;
  if (i->ic_flags==(ICF_LOCK|ICF_ARG2_TO_INT)) res|=16;
  if (e->arg1.type==MDF_STK+RT_I64 && e->arg2.type==MDF_IMM+RT_I64) res|=32;
  if (e->arg2.disp==-7 && d->arg1.disp==-7) res|=64;
  if (y->arg1.type==MDF_DISP+RT_U8 && y->arg1.disp==-31 && y->arg1.reg==6) res|=128;
  if (y->ic_flags==(ICF_RES_NOT_USED|ICF_ARG1_TO_F64)) res|=256;
  if (y->arg2.disp(F64)==-9.0) res|=512;
  if (cc->ps->ptr==1 && cc->ps->stk[1]==z && !cc->ps->ptr2) res|=1024;
  if (!a->res.type.mode && a->arg1.type==RT_U64 && x->ic_code==IC_NOP2) res|=2048;
  COCDel(cc,&cc->coc);
  return res;
}

I64 PassSix(CCmpCtrl *cc)
{
  CIntermediateCode *a,*b,*i,*j,*k,*d,*e;
  I64 res=0,sp=0,mask=0;
  CHashFun *f=CAlloc(sizeof(CHashFun));
  CPrsStk *ps=cc->ps;
  ps->ptr=0;
  cc->pass=6;
  COCInit(cc);
  a=PassNode(cc,IC_ADD_CONST,ICF_LOCK,I32_MAX+1);
  a->arg1.type=a->res.type=MDF_REG+RT_I64;
  a->arg1.reg=3;
  PassNode(cc,IC_NOP2);
  b=PassNode(cc,IC_DEREF,ICF_ARG1_WAS_STK);
  b->arg1.type=MDF_REG+RT_I64;
  b->arg1_type_pointed_to=RT_U32;
  if (!OptIC6(b)) res|=1;
  a->ic_data=I32_MIN;
  a->arg1.reg=12;
  if (!OptIC6(b)) res|=2;
  a->arg1.reg=3;
  if (OptIC6(b) && b->ic_code==IC_MOV && b->ic_flags==ICF_LOCK) res|=4;
  if (b->arg1.reg==3 && b->arg1.disp==I32_MIN && b->arg1.type==MDF_DISP+RT_U32) res|=8;
  if (a->ic_code==IC_NOP2 && a->ic_data==-1) res|=16;
  a->ic_code=IC_ADD_CONST;
  a->arg1.type=MDF_DISP+RT_I64;
  a->res.type=MDF_REG+RT_I64;
  b->ic_code=IC_DEREF;
  b->ic_flags=ICF_ARG1_WAS_STK;
  b->arg1.type=MDF_REG+RT_I64;
  b->arg1.reg=6;
  if (OptIC6(b) && a->ic_code==IC_MOV && b->arg1.reg==6 && b->arg1.disp==-1) res|=32;
  i=PassNode(cc,IC_IMM_I64);
  i->res.type=MDF_STK+RT_U16;
  OptPass6Lag(cc,ps,i,&sp,1,&mask);
  if (i->res.type==MDF_REG+RT_U16 && i->res.reg==9 && sp==1 && mask==512) res|=64;
  f->clobbered_reg_mask=0x600;
  j=PassNode(cc,IC_CALL_START,0,f);
  OptPass6Lag(cc,ps,j,&sp,1,&mask);
  if (j->ic_data==512 && ps->ptr==2 && mask==0x600) res|=128;
  k=PassNode(cc,IC_CALL_END);
  sp=3;
  OptPass6Lag(cc,ps,k,&sp,1,&mask);
  if (k->ic_data==512 && !ps->ptr && sp==1) res|=256;
  f->flags=1<<Ff_INTERNAL;
  mask=0;
  j->ic_data=f;
  OptPass6Lag(cc,ps,j,&sp,1,&mask);
  if (!j->ic_data && !mask) res|=512;
  k->ic_code=IC_CALL_END2;
  OptPass6Lag(cc,ps,k,&sp,1,&mask);
  if (!ps->ptr && k->ic_data==512) res|=1024;
  d=PassNode(cc,IC_ADD);
  d->arg1.type=d->arg2.type=MDF_STK+RT_I64;
  d->res.type=MDF_STK+RT_F64;
  sp=2;
  OptPass6Lag(cc,ps,d,&sp,1,&mask);
  if (d->arg2.type==MDF_STK+RT_I64 && d->arg1.reg==9 && d->res.reg==9 && !d->ic_flags)
    res|=2048;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  cc->htc.fun=f;
  cc->opts=0;
  cc->flags&=~CCF_NO_REG_OPT;
  a=PassNode(cc,IC_IMM_I64);
  a->res.type=MDF_STK+RT_I64;
  PassNode(cc,IC_END_EXP);
  b=PassNode(cc,IC_SUB);
  b->arg1.type=MDF_STK+RT_I64;
  b->res.type=MDF_STK+RT_I64;
  i=PassNode(cc,IC_ASSIGN,ICF_BY_VAL|ICF_RES_NOT_USED|ICF_LOCK);
  i->arg2.type=MDF_STK+RT_I64;
  i->arg1.type=MDF_DISP+RT_I64;
  i->arg1.reg=5;
  i->arg1.disp=-80;
  i->arg1_type_pointed_to=RT_U16;
  j=PassNode(cc,IC_IMM_I64);
  j->res.type=MDF_STK+RT_I32;
  k=PassNode(cc,IC_LABEL);
  d=PassNode(cc,IC_RETURN_VAL);
  d->arg1.type=MDF_STK+RT_I32;
  e=PassNode(cc,IC_LABEL);
  OptPass6(cc);
  if (a->next==b && b->next==j && j->last==b) res|=4096;
  if (a->res.reg==8 && b->arg1.reg==8 && a->res.type==MDF_REG+RT_I64) res|=8192;
  if (b->res.reg==5 && b->res.disp==-80 && b->res.type==MDF_DISP+RT_U16) res|=16384;
  if (b->ic_flags==(ICF_LOCK|ICF_RES_NOT_USED|ICF_USE_INT)) res|=32768;
  if (j->res.reg==9 && d->arg1.reg==9 && j->res.type==MDF_REG+RT_I32) res|=65536;
  if (f->used_reg_mask==0x33F && f->clobbered_reg_mask==0x33F) res|=131072;
  if (k->ic_flags==ICF_USE_INT && !e->ic_flags) res|=262144;
  if (!ps->ptr && !ps->ptr2) res|=524288;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  cc->flags|=CCF_NO_REG_OPT;
  a=PassNode(cc,IC_ADD);
  a->res.type=MDF_STK+RT_U32;
  b=PassNode(cc,IC_ASSIGN,ICF_BY_VAL|ICF_RES_NOT_USED|ICF_ARG2_TO_F64);
  b->arg2.type=MDF_STK+RT_I64;
  i=PassNode(cc,IC_IMM_I64);
  i->res.type=MDF_STK+RT_U8;
  PassNode(cc,IC_LABEL);
  j=PassNode(cc,IC_MOV,ICF_PUSH_RES);
  j->arg1.type=MDF_STK+RT_U8;
  j->res.type=MDF_REG+RT_I64;
  PassNode(cc,IC_LABEL);
  OptPass6(cc);
  if (a->next==b && b->arg2.type==MDF_REG+RT_I64 && !b->arg2.reg) res|=1<<20;
  if (a->res.type==MDF_REG+RT_U32 && !a->res.reg) res|=1<<21;
  if (i->res.type==MDF_STK+RT_U8 && j->arg1.type==MDF_STK+RT_U8) res|=1<<22;
  if (j->res.type==MDF_REG+RT_I64 && f->used_reg_mask==0x13F) res|=1<<23;
  cc->htc.fun=NULL;
  Free(f);
  COCDel(cc,&cc->coc);
  return res;
}

U0 OptStackProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  I64 res;
  cc->ps=CAlloc(sizeof(CPrsStk));
  res=PassFive(cc);
  res|=PassSix(cc)<<12;
  CmpCtrlDel(cc);
  "Opt stack %X DONE\n",res;
}
OptStackProbe;
