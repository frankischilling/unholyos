// Linked optimizer records from Terry A. Davis's Compiler/OptLib.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import U0 OptSetNOP1(CIntermediateCode *i);
import U0 OptSetNOP2(CIntermediateCode *i,I64 delta=1);
import CIntermediateCode *OptFree(CIntermediateCode *i);
import CIntermediateCode *OptLag(CIntermediateCode *i);
import CIntermediateCode *OptLag1(CIntermediateCode *i);
import CIntermediateCode *OptLag2(CIntermediateCode *i);
import CIntermediateCode *OptLead1(CIntermediateCode *i);
import I64 CmpOffset2Reg(I64 offset,COptReg *regs);
import Bool OptFixupBinaryOp1(CIntermediateCode *i,CIntermediateCode *a,CIntermediateCode *b,Bool *u);
import Bool OptFixupBinaryOp2(CIntermediateCode **a,CIntermediateCode **b);
import Bool OptFixupUnaryOp(CIntermediateCode *i,CIntermediateCode *a,Bool *u);
import U0 OptFixSizeOf(CIntermediateCode *a,CIntermediateCode *p,CHashClass *c);
import I64 CmpRawType(CHashClass *c);
import I64 CmpRawTypePointed(CHashClass *c);
import U0 CmpMinTypePointed(CIntermediateCode *i,I64 pt);
import U0 CmpF1PushPop(CIntermediateCode *i,CIntermediateCode *b);
import U0 CmpF2PushPop(CIntermediateCode *i,CIntermediateCode *a,CIntermediateCode *b);
import I64 OptMVCompare(I64 *x,I64 *y);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 OptSetNOP1(CIntermediateCode *i);
extern U0 OptSetNOP2(CIntermediateCode *i,I64 delta=1);
extern CIntermediateCode *OptFree(CIntermediateCode *i);
extern CIntermediateCode *OptLag(CIntermediateCode *i);
extern CIntermediateCode *OptLag1(CIntermediateCode *i);
extern CIntermediateCode *OptLag2(CIntermediateCode *i);
extern CIntermediateCode *OptLead1(CIntermediateCode *i);
extern I64 CmpOffset2Reg(I64 offset,COptReg *regs);
extern Bool OptFixupBinaryOp1(CIntermediateCode *i,CIntermediateCode *a,CIntermediateCode *b,Bool *u);
extern Bool OptFixupBinaryOp2(CIntermediateCode **a,CIntermediateCode **b);
extern Bool OptFixupUnaryOp(CIntermediateCode *i,CIntermediateCode *a,Bool *u);
extern U0 OptFixSizeOf(CIntermediateCode *a,CIntermediateCode *p,CHashClass *c);
extern I64 CmpRawType(CHashClass *c);
extern I64 CmpRawTypePointed(CHashClass *c);
extern U0 CmpMinTypePointed(CIntermediateCode *i,I64 pt);
extern U0 CmpF1PushPop(CIntermediateCode *i,CIntermediateCode *b);
extern U0 CmpF2PushPop(CIntermediateCode *i,CIntermediateCode *a,CIntermediateCode *b);
extern I64 OptMVCompare(I64 *x,I64 *y);
#endif

U0 OptLibProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *a,*b,*i,*p,*q,*s,*t;
  CHashClass *c=cmp.internal_types[RT_I64],*f=cmp.internal_types[RT_F64],
    *u=cmp.internal_types[RT_U64],*ch=cmp.internal_types[RT_U8];
  I64 res=0,x=13,y=51,k,mask=1<<ICf_DONT_PUSH_FLOAT0;
  Bool uns=FALSE;
  COptReg regs[16];
  COCInit(cc);
  a=ICAdd(cc,IC_IMM_I64,4,c);
  b=ICAdd(cc,IC_NOP1,0,c);
  i=ICAdd(cc,IC_END_EXP,0,c);
  p=ICAdd(cc,IC_NOP2,0,c);
  q=ICAdd(cc,IC_ADD,0,c,ICF_LOCK);
  if (!OptLag(a) && OptLag1(a)==&cc->coc.coc_head && !OptLag2(a))
    res|=1;
  if (OptLag(q)==p && OptLag1(q)==i && OptLag2(q)==p)
    res|=2;
  if (OptLead1(a)==i && OptLead1(i)==q && !OptLead1(q))
    res|=4;
  if (!OptFree(p) && i->next==q && q->last==i && OptLag(q)==a && OptLag2(q)==i)
    res|=8;
  q->arg1.type=MDF_REG+RT_U16;
  q->arg2.type=MDF_IMM+RT_I64;
  q->res.type=MDF_STK+RT_F64;
  OptSetNOP2(q,-3);
  if (q->ic_code==IC_NOP2 && q->ic_data==-3 && q->ic_flags==ICF_LOCK)
    res|=16;
  if (q->arg1.type==RT_U16 && q->res.type==RT_F64 && q->arg2.type==MDF_IMM+RT_I64)
    res|=32;
  OptSetNOP1(q);
  if (q->ic_code==IC_NOP1 && !q->ic_flags && q->ic_data==-3)
    res|=64;
  for (k=0;k<16;k++) regs[k].offset=-k*8;
  if (CmpOffset2Reg(-120,regs)==15 && CmpOffset2Reg(9,regs)==-1 &&
      OptMVCompare(&x,&y)==38 && OptMVCompare(&y,&x)==-38)
    res|=128;
  if (!CmpRawType(NULL) && CmpRawType(f)==RT_F64 && CmpRawTypePointed(f+1)==RT_F64)
    res|=256;
  if (!CmpRawTypePointed(NULL) && CmpRawTypePointed(ch+2)==RT_PTR)
    res|=512;
  i->arg1_type_pointed_to=RT_I32;
  CmpMinTypePointed(i,RT_U8);
  if (i->arg1_type_pointed_to==RT_I32)
    res|=1024;
  a->ic_code=IC_MUL;
  a->t.arg2_tree=b;
  b->ic_code=IC_SIZEOF;
  OptFixSizeOf(a,q,f+1);
  if (b->ic_code==IC_IMM_I64 && b->ic_data==8 && q->ic_class==f+1)
    res|=2048;
  b->ic_code=IC_SIZEOF;
  OptFixSizeOf(a,a,ch+1);
  if (b->ic_data==1 && b->ic_class==ch+1)
    res|=4096;
  b->ic_code=IC_SIZEOF;
  OptFixSizeOf(a,q,c);
  if (a->ic_code==IC_NOP1 && b->ic_code==IC_NOP1)
    res|=8192;
  a->ic_code=b->ic_code=IC_IMM_I64;
  a->ic_class=u;
  b->ic_class=c;
  a->ic_flags=ICF_LOCK;
  i->ic_code=IC_ADD;
  if (OptFixupBinaryOp1(i,a,b,&uns)==1 && uns && i->ic_class==u)
    res|=16384;
  if (i->ic_flags==ICF_LOCK && a->ic_code==IC_NOP1 && !a->ic_flags && b->ic_code==IC_NOP1)
    res|=32768;
  a->ic_class=c;
  b->ic_class=f;
  a->ic_code=IC_IMM_I64;
  b->ic_code=IC_IMM_F64;
  a->ic_data=-3;
  if (OptFixupBinaryOp1(i,a,b,&uns)==2 && i->ic_class==f && a->ic_class==f)
    res|=0x10000;
  if (a->ic_data==0xC008000000000000 && a->ic_code==IC_NOP1 && uns)
    res|=0x20000;
  a->ic_code=IC_DEREF;
  b->ic_code=IC_IMM_I64;
  b->ic_class=c;
  b->ic_data=0;
  i->ic_code=IC_LESS;
  q->ic_code=IC_END_EXP;
  if (!OptFixupBinaryOp1(i,a,b,&uns) && !uns && i->ic_class==c && b->ic_class==c)
    res|=0x40000;
  if (b->ic_code==IC_IMM_F64 && a->ic_class==c)
    res|=0x80000;
  b->ic_code=IC_IMM_I64;
  s=a;
  t=b;
  if (OptFixupBinaryOp2(&s,&t) && s==b && t==a)
    res|=0x100000;
  b->ic_flags=ICF_RES_TO_F64;
  if (!OptFixupBinaryOp2(&s,&t) && s==b)
    res|=0x200000;
  b->ic_class=f;
  b->ic_data=2;
  if (OptFixupUnaryOp(i,b,&uns)==2 && b->ic_code==IC_NOP1 && b->ic_data==0x4000000000000000)
    res|=0x400000;
  b->ic_class=u;
  b->ic_code=IC_IMM_I64;
  if (OptFixupUnaryOp(i,b,&uns)==1 && uns && i->ic_class==u)
    res|=0x800000;
  i->ic_flags=0;
  a->ic_flags=ICF_RES_TO_F64;
  b->ic_code=IC_MOV;
  CmpF2PushPop(i,a,b);
  if (i->ic_flags==mask)
    res|=0x1000000;
  i->ic_flags=0;
  b->ic_flags=ICF_RES_TO_F64;
  CmpF2PushPop(i,a,b);
  if (!i->ic_flags)
    res|=0x2000000;
  CmpF1PushPop(i,b);
  if (i->ic_flags==mask)
    res|=0x4000000;
  i->ic_flags=a->ic_flags=0;
  CmpF2PushPop(i,a,b);
  if (i->ic_flags==mask)
    res|=0x8000000;
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  "Opt lib %X DONE\n",res;
}
OptLibProbe;
