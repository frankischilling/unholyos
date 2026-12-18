// Linked optimizer records from Terry A. Davis's Compiler/OptPass3.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
import U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
extern U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
#endif

CIntermediateCode *RegNode(CCmpCtrl *cc,I64 op,I64 val=0,I64 flags=0,I64 ty=RT_I64)
{
  CIntermediateCode *i=ICAdd(cc,op,val,cmp.internal_types[ty],flags);
  MemSet(&i->arg1,0,3*sizeof(CICArg)+1);
  i->t.arg1_class=i->t.arg2_class=i->ic_class;
  i->t.arg1_tree=i->last->last;
  i->t.arg2_tree=i->last;
  return i;
}

CIntermediateCode *RegFrame(CCmpCtrl *cc,I64 off,Bool load=TRUE)
{
  CIntermediateCode *i;
  RegNode(cc,IC_RBP);
  RegNode(cc,IC_IMM_I64,off);
  i=RegNode(cc,IC_ADD);
  if (load)
    i=RegNode(cc,IC_DEREF);
  RegNode(cc,IC_END_EXP);
  return i;
}

I64 RegVars(CCmpCtrl *cc,COptReg *r)
{
  CHashFun *f=CAlloc(sizeof(CHashFun));
  CMemberLst *m=CAlloc(12*sizeof(CMemberLst));
  CIntermediateCode *a,*b,*e;
  I64 res=0,i,j;
  COCInit(cc);
  cc->htc.fun=f;
  f->member_cnt=12;
  f->member_lst_and_root=m;
  f->used_reg_mask=0xFFFF;
  for (i=0;i<12;i++) {
    if (i<11) m[i].next=&m[i+1];
    m[i].str="Local";
    m[i].size=8;
    m[i].offset=-8*(i+1);
    m[i].reg=REG_UNDEF;
    m[i].member_class=cmp.internal_types[RT_I64];
  }
  m[0].reg=REG_R8;
  m[1].reg=REG_ALLOC;
  m[2].reg=REG_NONE;
  m[3].member_class=cmp.internal_types[RT_F64];
  m[4].member_class=cmp.internal_types[RT_U8]+1;
  a=RegFrame(cc,-40);
  b=RegFrame(cc,-48,FALSE);
  e=RegFrame(cc,-40);
  for (i=6;i<12;i++)
    for (j=i;j<12;j++)
      RegFrame(cc,m[i].offset);
  RegFrame(cc,-24);
  RegFrame(cc,-32);
  OptPass3(cc,r);
  if (a->ic_code==IC_MOV && a->arg1.type==MDF_DISP+RT_I64 && a->arg1.reg==5 &&
      a->arg1.disp==-40 && a->arg1_type_pointed_to==RT_I64) res|=1;
  if (a==cc->coc.coc_head.next && a->next->next==b && b->next->next==e) res|=2;
  if (b->ic_code==IC_LEA && b->arg1.disp==-48 && b->arg1.reg==5) res|=4;
  if (m[5].reg==REG_UNDEF && m[3].reg==REG_UNDEF && m[2].reg==REG_NONE) res|=8;
  if (m[0].reg==8 && r[8].m==m && r[8].offset==-8) res|=16;
  if (m[1].reg==12 && r[12].m==m+1 && r[12].offset==-16) res|=32;
  if (m[6].reg==13 && r[13].offset==-56) res|=64;
  if (m[7].reg==6 && m[8].reg==7 && m[9].reg==10) res|=128;
  if (6<=m[4].reg<16 && r[m[4].reg].m==m+4 && r[m[4].reg].offset==-40) res|=256;
  if (r[5].offset==I64_MAX && !r[5].m && f->used_reg_mask==0xFFFF) res|=512;
  if (cc->ps->ptr==0 && cc->ps->ptr2==0) res|=1024;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  for (i=1;i<12;i++) m[i].reg=REG_ALLOC;
  cc->opts=1<<OPTf_NO_REG_VAR;
  RegFrame(cc,-16);
  OptPass3(cc,r);
  if (!r[6].m && r[8].m==m && m[1].reg==REG_ALLOC && f->used_reg_mask==0x33F)
    res|=2048;
  cc->opts=0;
  COCDel(cc,&cc->coc);
  cc->htc.fun=NULL;
  Free(m);
  Free(f);
  return res;
}

I64 RegBranches(CCmpCtrl *cc,COptReg *r)
{
  I64 res=0;
  CIntermediateCode *a,*b,*i,*j,*d,*e,*s,*t,*u,*v,*x,*y,*z;
  CCodeMisc *lb,*fwd,*go;
  CAOT *block=CAlloc(sizeof(CAOT));
  CAOTImportExport *ie=CAlloc(sizeof(CAOTImportExport));
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_LABEL);
  fwd=lb->fwd=COCMiscNew(cc,CMT_LABEL);
  go=COCMiscNew(cc,CMT_GOTO_LABEL);
  go->str=StrNew("Probe");
  go->flags=CMF_DEFINED;
  QueInit(&block->next_ie);
  ie->str=go->str;
  ie->type=IET_REL_I32;
  ie->flags=IEF_GOTO_LABEL;
  QueIns(ie,block->last_ie);
  RegNode(cc,IC_ASM,block);
  RegNode(cc,IC_NOP1);
  RegNode(cc,IC_IMM_I64,0);
  a=RegNode(cc,IC_BR_ZERO,lb);
  RegNode(cc,IC_IMM_I64,0);
  RegNode(cc,IC_BR_NOT_ZERO,lb);
  b=RegNode(cc,IC_IMM_I64,0x8000000000000000);
  RegNode(cc,IC_REG);
  i=RegNode(cc,IC_BR_AND_ZERO,lb);
  RegNode(cc,IC_REG);
  j=RegNode(cc,IC_IMM_I64,0x20);
  d=RegNode(cc,IC_BR_AND_NOT_ZERO,lb,ICF_PUSH_CMP);
  RegNode(cc,IC_IMM_F64,0,,RT_F64);
  RegNode(cc,IC_REG);
  e=RegNode(cc,IC_BR_EQU_EQU,lb);
  RegNode(cc,IC_REG);
  RegNode(cc,IC_IMM_I64);
  s=RegNode(cc,IC_BR_NOT_EQU,lb);
  t=RegNode(cc,IC_IMM_I64,-5,ICF_RES_TO_F64);
  RegNode(cc,IC_END_EXP);
  u=RegNode(cc,IC_IMM_F64,0x401F000000000000,ICF_RES_TO_INT,RT_F64);
  RegNode(cc,IC_END_EXP);
  v=RegNode(cc,IC_REG,0,ICF_RES_TO_F64);
  x=RegNode(cc,IC_UNARY_MINUS);
  RegNode(cc,IC_END_EXP);
  RegNode(cc,IC_REG);
  RegNode(cc,IC_IMM_I64,61,ICF_LOCK);
  y=RegNode(cc,IC_SUB);
  RegNode(cc,IC_END_EXP);
  RegNode(cc,IC_IMM_I64,15);
  RegNode(cc,IC_REG);
  z=RegNode(cc,IC_ADD);
  OptPass3(cc,r);
  if (go->use_cnt==1) res|=1;
  if (a->ic_code==IC_JMP && !a->arg1.type && a->last->ic_code==IC_ASM) res|=2;
  if (a->next==b && b->last==a) res|=4;
  if (i->ic_code==IC_BR_NOT_BT && b->ic_data==63) res|=8;
  if (i->ic_flags&ICF_BY_VAL && !(i->ic_flags&ICF_SWAP)) res|=16;
  if (d->ic_code==IC_BR_BT && j->ic_data==5) res|=32;
  if (d->ic_flags&ICF_BY_VAL && d->ic_flags&ICF_SWAP) res|=64;
  if (lb->use_cnt==1 && fwd->use_cnt==4) res|=128;
  if (e->ic_code==IC_BR_ZERO && !e->arg2.type && e->arg1.type==MDF_STK+RT_I64) res|=256;
  if (s->ic_code==IC_BR_NOT_ZERO && !s->arg2.type && s->last->ic_code==IC_REG) res|=512;
  if (t->ic_code==IC_IMM_F64 && t->ic_data(F64)==-5.0) res|=1024;
  if (t->res.type==MDF_STK+RT_I64 && t->ic_flags==ICF_RES_WAS_STK) res|=2048;
  if (u->ic_code==IC_IMM_I64 && u->ic_data==7) res|=4096;
  if (u->res.type==MDF_STK+RT_F64 && u->ic_flags==ICF_RES_WAS_STK) res|=8192;
  if (x->arg1.type==MDF_STK+RT_F64 && x->arg1_type_pointed_to==RT_F64) res|=16384;
  if (x->ic_flags==(ICF_ARG1_WAS_STK|ICF_RES_WAS_STK) && x->last==v) res|=32768;
  if (y->ic_code==IC_SUB_CONST && y->ic_data==61 && !y->arg2.type) res|=65536;
  if (y->ic_flags&ICF_LOCK && y->last->ic_code==IC_REG) res|=131072;
  if (z->ic_code==IC_ADD_CONST && z->ic_data==15 && !z->arg2.type) res|=262144;
  if (cc->ps->ptr==1 && cc->ps->stk[1]==z) res|=524288;
  COCDel(cc,&cc->coc);
  Free(ie);
  Free(block);
  return res;
}

I64 RegWarnings(CCmpCtrl *cc,COptReg *r)
{
  CHashFun *f=CAlloc(sizeof(CHashFun));
  CMemberLst *m=CAlloc(4*sizeof(CMemberLst));
  CHashClass *c=CAlloc(sizeof(CHashClass));
  CDoc *doc=DocNew,*old=Fs->put_doc;
  I64 i,res=0;
  U8 *s;
  Bool raw=Raw(OFF);
  COCInit(cc);
  cc->htc.fun=f;
  f->str="RegFun";
  f->member_cnt=4;
  f->member_lst_and_root=m;
  c->type=HTT_INTERNAL_TYPE;
  c->raw_type=RT_U8;
  c->str="MybOOlType";
  for (i=0;i<4;i++) {
    if (i<3) m[i].next=&m[i+1];
    m[i].size=1;
    m[i].offset=-1-i;
    m[i].reg=REG_ALLOC;
    m[i].member_class=cmp.internal_types[RT_U8];
  }
  m[0].str="quiet";
  m[0].member_class=c;
  m[1].str="narrow";
  m[2].str="first";
  m[3].str="again";
  m[2].reg=m[3].reg=6;
  Fs->put_doc=doc;
  OptPass3(cc,r);
  Fs->put_doc=old;
  Raw(raw);
  s=DocSave(doc);
  if (!StrMatch("quiet",s) && m[0].reg<16) res|=1;
  if (StrMatch("Using 64-bit reg var.",s) && StrMatch("narrow",s)) res|=2;
  if (StrMatch("Reg in use",s) && StrMatch("again",s)) res|=4;
  if (r[6].m==m+3 && r[6].offset==-4 && f->used_reg_mask==0x4C0) res|=8;
  Free(s);
  DocDel(doc);
  cc->htc.fun=NULL;
  COCDel(cc,&cc->coc);
  Free(c);
  Free(m);
  Free(f);
  return res;
}

U0 OptRegsProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  COptReg r[16];
  I64 res;
  cc->ps=CAlloc(sizeof(CPrsStk));
  cc->opts=0;
  cc->pass=3;
  res=RegVars(cc,r);
  res|=RegBranches(cc,r)<<12;
  res|=RegWarnings(cc,r)<<32;
  CmpCtrlDel(cc);
  "Opt regs %X DONE\n",res;
}
OptRegsProbe;
