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

CIntermediateCode *OeNode(CCmpCtrl *cc,I64 op,I64 data=0)
{
  CIntermediateCode *i=ICAdd(cc,op,data,NULL);
  MemSet(&i->arg1,0,3*sizeof(CICArg)+1);
  return i;
}

I64 OeLayout(CCmpCtrl *cc,U8 *buf)
{
  I64 res=0,n;
  CCodeMisc *lb,*fwd,*str,*flt;
  CIntermediateCode *j,*i,*ret;
  CDbgInfo *dbg=NULL;
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_LABEL);
  fwd=COCMiscNew(cc,CMT_LABEL);
  fwd->fwd=lb;
  str=COCMiscNew(cc,CMT_STR_CONST);
  str->str=StrNew("XYZ");
  str->st_len=4;
  flt=COCMiscNew(cc,CMT_FLOAT_CONSTS);
  flt->num_consts=1;
  flt->float_consts=MAlloc(8);
  flt->float_consts[0]=1.25;
  cc->last_line_num=cc->min_line=19;
  cc->max_line=22;
  j=OeNode(cc,IC_JMP,fwd);
  OeNode(cc,IC_NOP1);
  OeNode(cc,IC_RET);
  cc->last_line_num=21;
  OeNode(cc,IC_LABEL,lb);
  i=OeNode(cc,IC_RETURN_VAL);
  i->arg1.type=MDF_IMM+RT_I64;
  i->arg1.disp=42;
  cc->last_line_num=22;
  ret=OeNode(cc,IC_RET);
  cc->pass=7;
  n=OptPass789A(cc,NULL,NULL,NULL);
  if (j->ic_cnt==5 && lb->addr==6 && j->next->ic_code==IC_RET) res|=1;
  cc->pass=8;
  if (OptPass789A(cc,NULL,NULL,NULL)==n-3 && j->ic_flags&ICF_SHORT_JMP) res|=2;
  cc->pass=9;
  n=OptPass789A(cc,NULL,NULL,NULL);
  if (lb->addr==3 && i->ic_flags&ICF_CODE_FINAL && !(j->ic_flags&ICF_CODE_FINAL)) res|=4;
  cc->pass=10;
  if (OptPass789A(cc,NULL,buf,&dbg)==n && buf[0]==0xEB && buf[1]==1 && buf[2]==0xC3) res|=8;
  if (dbg && dbg->min_line==19 && dbg->max_line==22 && dbg->body[0]==buf && !dbg->body[1]) res|=16;
  if (dbg && dbg->body[2]==buf+3 && dbg->body[3]==buf+n-13 && dbg->body[4]==buf+n) res|=32;
  if (str->addr==n-12 && flt->addr==n-8 && !StrCmp(buf+n-12,"XYZ") &&
      *(buf+n-8)(F64 *)==1.25) res|=64;
  if (ret->ic_cnt==1 && buf[n-13]==0xC3 && res&8 && Call(buf)==42) res|=128;
  Free(dbg);
  COCDel(cc,&cc->coc);
  return res;
}

I64 OeTables(CCmpCtrl *cc,U8 *buf)
{
  CCodeMisc *a,*b,*t;
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOTAbsAddr *p;
  CDbgInfo *dbg=NULL;
  I64 res=0,n,j;
  COCInit(cc);
  cc->flags|=CCF_AOT_COMPILE;
  cc->aotc=ctrl;
  ctrl->rip=0x2000;
  a=COCMiscNew(cc,CMT_LABEL);
  a->addr=0xA0;
  b=COCMiscNew(cc,CMT_LABEL);
  b->addr=0x97;
  for (j=0;j<3;j++) {
    t=COCMiscNew(cc,CMT_JMP_TABLE);
    t->range=2;
    t->begin=a;
    t->jmp_table=MAlloc(16);
    t->jmp_table[0]=b;
    t->jmp_table[1]=a;
    if (!j) t->flags=CMF_I8_JMP_TABLE;
    if (j==1) t->flags=CMF_I16_JMP_TABLE;
  }
  OeNode(cc,IC_ABS_ADDR,0x0123456789ABCDEF)->res.type=MDF_REG+RT_I64;
  OeNode(cc,IC_RIP)->res.type=MDF_REG+RT_I64;
  OeNode(cc,IC_CALL_INDIRECT2,0x12345678);
  cc->pass=9;
  n=OptPass789A(cc,NULL,NULL,NULL);
  if (!ctrl->abss && n==46 && t->addr==38) res|=1;
  cc->pass=10;
  if (OptPass789A(cc,NULL,buf,&dbg)==46 && dbg->body[4]==0x202E) res|=2;
  if (*(buf+2)(I64 *)==0x0123456789ABCDEF && *(buf+12)(I64 *)==0x200A) res|=4;
  if (*(buf+22)(I64 *)==0x12345678 && buf[30]==0xFF && buf[31]==0x13) res|=8;
  if (buf[32]==0xF7 && !buf[33] && *(buf+34)(I16 *)==-9 && !*(buf+36)(I16 *)) res|=16;
  if (*(buf+38)(U32 *)==0x2097 && *(buf+42)(U32 *)==0x20A0) res|=32;
  p=ctrl->abss;
  if (p && p->type==AAT_ADD_U32 && p->rip==0x202A && p->next->rip==0x2026) res|=64;
  p=p->next->next;
  if (p && p->type==AAT_ADD_U64 && p->rip==0x2016 && p->next->rip==0x200C &&
      p->next->next->rip==0x2002 && !p->next->next->next) res|=128;
  LinkedLstDel(ctrl->abss);
  Free(dbg);
  cc->aotc=NULL;
  cc->flags&=~CCF_AOT_COMPILE;
  Free(ctrl);
  COCDel(cc,&cc->coc);
  return res;
}

I64 OeFloat(CCmpCtrl *cc,U8 *buf)
{
  CIntermediateCode *i;
  I64 res=0,n,k;
  for (k=0;k<2;k++) {
    COCInit(cc);
    i=OeNode(cc,IC_SUB);
    i->arg1.type=i->arg2.type=MDF_IMM+RT_F64;
    i->arg1.disp=0x401B000000000000;
    i->arg2.disp=0x4002000000000000;
    i->res.type=MDF_REG+RT_F64;
    i->ic_flags=ICF_USE_F64|ICF_RES_TO_INT;
    if (k) {
      i->arg1.type=MDF_IMM+RT_I64;
      i->arg1.disp=9;
      i->ic_flags|=ICF_ARG1_TO_F64;
    } else {
      i->arg2.type=MDF_IMM+RT_I64;
      i->arg2.disp=1;
      i->ic_flags|=ICF_ARG2_TO_F64;
    }
    OeNode(cc,IC_RET);
    cc->pass=7;
    n=OptPass789A(cc,NULL,NULL,NULL);
    if (cc->last_float_op_ic==i && !(i->ic_flags&ICF_CODE_FINAL)) res|=1<<(4*k);
    if (i->arg1.type&MDF_IMM && i->arg2.type&MDF_IMM) res|=2<<(4*k);
    cc->pass=8;
    if (OptPass789A(cc,NULL,NULL,NULL)<n) res|=4<<(4*k);
    cc->pass=9;
    n=OptPass789A(cc,NULL,NULL,NULL);
    cc->pass=10;
    if (OptPass789A(cc,NULL,buf,NULL)==n && Call(buf)==5+k) res|=8<<(4*k);
    COCDel(cc,&cc->coc);
  }
  return res;
}

I64 OeFrame(CCmpCtrl *cc,U8 *buf)
{
  CHashFun *f=CAlloc(sizeof(CHashFun));
  COptReg *r=CAlloc(16*sizeof(COptReg));
  CIntermediateCode *e,*i,*l;
  I64 res=0,j,n;
  U8 noreg old_flag=sys_var_init_flag,noreg old_val=sys_var_init_val;
  cc->htc.fun=f;
  sys_var_init_flag=TRUE;
  sys_var_init_val=0x5A;
  for (j=0;j<3;j++) {
    COCInit(cc);
    e=OeNode(cc,IC_ENTER,8);
    i=OeNode(cc,IC_RETURN_VAL);
    i->arg1.type=MDF_DISP+RT_I64;
    i->arg1.reg=REG_RBP;
    i->arg1.disp=-8;
    l=OeNode(cc,IC_LEAVE,8);
    if (j==1) f->flags=1<<Ff_INTERRUPT|1<<Ff_HASERRCODE;
    if (j==2) {
      sys_var_init_flag=FALSE;
      f->flags=1<<Ff_ARGPOP|1<<Ff_NOARGPOP;
      f->arg_cnt=2;
    }
    cc->pass=7;
    n=OptPass789A(cc,r,NULL,NULL);
    cc->pass=10;
    OptPass789A(cc,r,buf,NULL);
    if (!j) {
      if (e->ic_cnt==30 && buf[24]==0x5A) res|=1;
      if (l->ic_cnt==2 && buf[n-2]==0xC9 && buf[n-1]==0xC3) res|=2;
      if (res==3 && Call(buf)==0x5A5A5A5A5A5A5A5A) res|=4;
    } else if (j==1) {
      if (e->ic_cnt>8 && e->ic_cnt<30 && buf[8]==0x50) res|=8;
      if (buf[n-2]==0x48 && buf[n-1]==0xCF) res|=16;
      if (*(buf+n-6)(U32 *)==0x08C48348) res|=32;
    } else {
      if (e->ic_cnt==8) res|=64;
      if (l->ic_cnt==2 && buf[n-1]==0xC3) res|=128;
    }
    COCDel(cc,&cc->coc);
  }
  sys_var_init_flag=old_flag;
  sys_var_init_val=old_val;
  cc->htc.fun=NULL;
  Free(f);
  Free(r);
  return res;
}

U0 OptEmitProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  U8 *buf=MAlloc(512,Fs->code_heap);
  I64 res=OeLayout(cc,buf);
  res|=OeTables(cc,buf)<<8;
  res|=OeFloat(cc,buf)<<16;
  res|=OeFrame(cc,buf)<<24;
  Free(buf);
  CmpCtrlDel(cc);
  "Opt emit %X DONE\n",res;
}
OptEmitProbe;
