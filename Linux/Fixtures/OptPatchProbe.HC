// Linked optimizer records from Terry A. Davis's Compiler/OptPass789A.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
import I64 OptPass789A(CCmpCtrl *cc,COptReg *regs,U8 *buf,CDbgInfo **dbg);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
extern I64 OptPass789A(CCmpCtrl *cc,COptReg *regs,U8 *buf,CDbgInfo **dbg);
#endif

CIntermediateCode *OpNode(CCmpCtrl *cc,I64 op,I64 data=0)
{
  CIntermediateCode *i=ICAdd(cc,op,data,NULL);
  MemSet(&i->arg1,0,3*sizeof(CICArg)+1);
  return i;
}


I64 OpImports(CCmpCtrl *cc,U8 *buf)
{
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CHashFun *f=CAlloc(sizeof(CHashFun));
  CHashGlblVar *g=CAlloc(sizeof(CHashGlblVar));
  CAOTHeapGlbl *hg=CAlloc(sizeof(CAOTHeapGlbl));
  I64 res=0;
  Bool old;
  COCInit(cc);
  QueIns(cc,Fs->last_cc);
  old=Btr(&cc->opts,OPTf_USE_IMM64);
  cc->flags|=CCF_AOT_COMPILE;
  cc->aotc=ctrl;
  ctrl->rip=0x300;
  OpNode(cc,IC_ADDR_IMPORT,g)->res.type=MDF_REG+RT_I64;
  OpNode(cc,IC_HEAP_GLBL,hg)->res.type=MDF_REG+RT_I64;
  OpNode(cc,IC_CALL_EXTERN,f);
  OpNode(cc,IC_CALL_IMPORT,f);
  cc->pass=9;
  if (OptPass789A(cc,NULL,NULL,NULL)==28 && !g->ie_lst && !hg->references &&
      !f->ext_lst && !f->ie_lst) res|=1;
  cc->pass=10;
  if (OptPass789A(cc,NULL,buf,NULL)==28 && buf[0]==0xB8 && buf[18]==0xE8) res|=2;
  if (g->ie_lst && g->ie_lst->type==IET_IMM_U32 && g->ie_lst->rip==0x301) res|=4;
  if (hg->references && hg->references->rip==0x30A && !ctrl->abss) res|=8;
  if (f->ext_lst && f->ext_lst->rip==0x313 && !f->ext_lst->next) res|=16;
  if (f->ie_lst && f->ie_lst->rip==0x318 && f->ie_lst->type==IET_REL_I32) res|=32;
  Bts(&cc->opts,OPTf_USE_IMM64);
  cc->flags|=CCF_NO_ABSS;
  ctrl->rip=0x600;
  if (OptPass789A(cc,NULL,buf,NULL)==35 && !g->ie_lst->next && !hg->references->next) res|=64;
  if (f->ie_lst->rip==0x619 && f->ie_lst->type==IET_IMM_I64 &&
      f->ie_lst->next->rip==0x318 && buf[34]==0xD3) res|=128;
  BEqu(&cc->opts,OPTf_USE_IMM64,old);
  QueRem(cc);
  LinkedLstDel(f->ext_lst);
  LinkedLstDel(f->ie_lst);
  LinkedLstDel(g->ie_lst);
  LinkedLstDel(hg->references);
  Free(f);
  Free(g);
  Free(hg);
  Free(ctrl);
  cc->aotc=NULL;
  cc->flags&=~(CCF_NO_ABSS|CCF_AOT_COMPILE);
  COCDel(cc,&cc->coc);
  return res;
}

I64 OpAssembly(CCmpCtrl *cc,U8 *buf)
{
  I64 res=0;
  CAOT *a=CAlloc(sizeof(CAOT));
  CAOTAbsAddr *p=CAlloc(sizeof(CAOTAbsAddr));
  CIntermediateCode *i,*j;
  CCodeMisc *lb;
  QueInit(a);
  QueInit(&a->next_ie);
  p->type=AAT_ADD_U64;
  p->rip=7;
  a->abss=p;
  a->aot_U8s=300;
  a->buf=CAlloc(300);
  a->buf[0]=0xB8;
  a->buf[1]=0x45;
  a->buf[5]=0xC3;
  a->buf[7]=16;
  a->buf[299]=0x9A;
  COCInit(cc);
  OpNode(cc,IC_RET);
  i=OpNode(cc,IC_ASM,a);
  cc->pass=7;
  if (OptPass789A(cc,NULL,NULL,NULL)==301 && i->ic_cnt==300) res|=1;
  cc->pass=10;
  if (OptPass789A(cc,NULL,buf,NULL)==301 && buf[300]==0x9A) res|=2;
  if (*(buf+8)(I64 *)==buf+17 && Call(buf+1)==0x45) res|=4;
  if (i->ic_flags&ICF_CODE_FINAL) res|=8;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_LABEL);
  OpNode(cc,IC_LABEL,lb);
  OpNode(cc,IC_RET);
  j=OpNode(cc,IC_JMP,lb);
  cc->pass=9;
  if (OptPass789A(cc,NULL,NULL,NULL)==3 && j->ic_flags&ICF_SHORT_JMP) res|=16;
  cc->pass=10;
  if (OptPass789A(cc,NULL,buf,NULL)==3 && buf[1]==0xEB && buf[2]==0xFD) res|=32;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_LABEL);
  lb->addr=2;
  j=OpNode(cc,IC_JMP,lb);
  OpNode(cc,IC_LABEL,lb);
  cc->pass=9;
  if (!OptPass789A(cc,NULL,NULL,NULL) && j->ic_code==IC_NOP1) res|=64;
  if (!OptPass789A(cc,NULL,NULL,NULL) && cc->coc.coc_head.next->ic_code==IC_LABEL) res|=128;
  COCDel(cc,&cc->coc);
  return res;
}

U64 OpBytes(CCmpCtrl *cc)
{
  I64 j,k,n;
  CIntermediateCode *i;
  U64 h=0xCBF29CE484222325;
  CCodeMisc *lb;
  static I64 ops[12]={IC_IN_U8,IC_IN_U16,IC_IN_U32,IC_OUT_U8,IC_OUT_U16,IC_OUT_U32,
      IC_CALL_INDIRECT,IC_CALL,IC_ADD_RSP,IC_JMP,IC_SUB_CALL,IC_BR_CARRY};
  COCInit(cc);
  i=OpNode(cc,IC_RET);
  lb=COCMiscNew(cc,CMT_LABEL);
  cc->pass=9;
  for (j=0;j<12;j++)
    for (n=-256;n<512;n++) {
      i->ic_code=ops[j];
      i->ic_flags=0;
      i->ic_data=n;
      if (j>=9) {
        lb->addr=n;
        i->ic_data=lb;
      }
      i->arg1.type=i->arg2.type=MDF_IMM+RT_I64;
      i->arg1.disp=i->arg2.disp=n;
      if (n>=384) {
        i->arg1.type=i->arg2.type=MDF_REG+RT_I64;
        i->arg1.reg=n&15;
        i->arg2.reg=n>>3&15;
      }
      OptPass789A(cc,NULL,NULL,NULL);
      h=(h^i->ic_cnt)*0x100000001B3;
      for (k=0;k<i->ic_cnt;k++)
        h=(h^i->ic_body[k])*0x100000001B3;
    }
  COCDel(cc,&cc->coc);
  return h;
}

U0 OptPatchProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  U8 *buf=MAlloc(512,Fs->code_heap);
  I64 res=OpImports(cc,buf);
  res|=OpAssembly(cc,buf)<<8;
  "Opt patch %X %X DONE\n",res,OpBytes(cc);
  Free(buf);
  CmpCtrlDel(cc);
}
OptPatchProbe;
