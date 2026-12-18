// Floating-point emission from Terry A. Davis's Compiler/BackFA.HC.
#ifaot
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import U0 ICFCvt(CCmpCtrl *cc,CIntermediateCode *i,I64 r1,CICType t2,I64 r2,I64 d2,Bool to_int,I64 pos,I64 rip);
import U0 ICFCvt2(CCmpCtrl *cc,CIntermediateCode *i,I64 r1,CICType t2,I64 r2,I64 d2,Bool to_int,I64 rip);
import U0 ICFUnaryMinus(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
import U0 ICFMod(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
import U0 ICFPow(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
import U0 ICFOp(CCmpCtrl *cc,CIntermediateCode *i,I64 op,U8 *buf,I64 rip);
import U0 ICFCmp(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
import U0 ICFModEqu(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
#else
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 ICFCvt(CCmpCtrl *cc,CIntermediateCode *i,I64 r1,CICType t2,I64 r2,I64 d2,Bool to_int,I64 pos,I64 rip);
extern U0 ICFCvt2(CCmpCtrl *cc,CIntermediateCode *i,I64 r1,CICType t2,I64 r2,I64 d2,Bool to_int,I64 rip);
extern U0 ICFUnaryMinus(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
extern U0 ICFMod(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
extern U0 ICFPow(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
extern U0 ICFOp(CCmpCtrl *cc,CIntermediateCode *i,I64 op,U8 *buf,I64 rip);
extern U0 ICFCmp(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICFModEqu(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
#endif

U0 FpReset(CCmpCtrl *cc,CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
  cc->cur_ic_float_op_num=0;
}

U0 FpArg(CICArg *a,I64 j)
{
  a->type=MDF_IMM+RT_F64;
  a->reg=0;
  a->disp=0;
  if (j==1) a->disp=0x3FF0000000000000;
  if (j==2) a->disp=0x4008000000000000;
  if (j==3) {
    a->type=MDF_REG+RT_F64;
    a->reg=9;
  }
  if (j==4) {
    a->type=MDF_DISP+RT_F64;
    a->reg=5;
    a->disp=-16;
  }
  if (j==5) {
    a->type=MDF_RIP_DISP32+RT_F64;
    a->disp=0x1337;
  }
  if (j==6) a->type=MDF_STK+RT_F64;
}

U64 FpSweep(CCmpCtrl *cc,CIntermediateCode *i,Bool arithmetic)
{
  U64 h=0xCBF29CE484222325;
  I64 j,k,n,op;
  static I64 ops[4]={0xC1DE01DCDC00,0xE9DE01DCDC04,0xC9DE01DCDC01,0xF9DE01DCDC06};
  for (n=0;n<8;n++)
    for (j=0;j<49;j++)
      for (op=0;op<4;op++) {
        FpReset(cc,i);
        if (n&1) i->ic_flags|=1<<ICf_DONT_PUSH_FLOAT0;
        if (n&2) i->ic_flags|=1<<ICf_DONT_POP_FLOAT0;
        if (n&4) i->ic_flags|=ICF_ALT_TEMPLATE;
        FpArg(&i->arg1,j%7);
        FpArg(&i->arg2,j/7);
        if (arithmetic)
          ICFOp(cc,i,ops[op],0x300,0x100);
        else if (op==0)
          ICFUnaryMinus(cc,i,0x300,0x100);
        else if (op==1)
          ICFCmp(cc,i,CMP_TEMPLATE_LESS+(j&3),0x100);
        else if (op==2)
          ICFCvt(cc,i,j&15,i->arg1.type,i->arg1.reg,i->arg1.disp,j&1,2,0x100);
        else
          ICFCvt2(cc,i,j&15,i->arg1.type,i->arg1.reg,i->arg1.disp,j&1,0x100);
        h=(h^i->ic_cnt)*0x100000001B3;
        for (k=0;k<i->ic_cnt;k++)
          h=(h^i->ic_body[k])*0x100000001B3;
      }
  return h;
}

I64 FpRun(CCmpCtrl *cc,CIntermediateCode *i,U8 *code)
{
  MemCpy(code,i->ic_body,i->ic_cnt);
  code[i->ic_cnt]=0xC3;
  FpReset(cc,i);
  return Call(code);
}

I64 FpPatches(CCmpCtrl *cc,CIntermediateCode *i)
{
  I64 res=0;
  CHashTable *table=HashTableNew(16),*save=cc->htc.hash_table_lst,*glbl=cc->htc.glbl_hash_table;
  CHashExport *ex;
  CAOTImportExport *ie;
  Bool old;
  QueIns(cc,Fs->last_cc);
  old=Btr(&cc->opts,OPTf_USE_IMM64);
  cc->htc.glbl_hash_table=cc->htc.hash_table_lst=table;
  cc->flags|=CCF_AOT_COMPILE;
  FpReset(cc,i);
  ICFPow(cc,i,NULL,0x100);
  ex=HashFind("SYS_POW",table,HTT_EXPORT_SYS_SYM);
  if (ex && ex->type&HTF_IMPORT && !ex->ie_lst) res|=1;
  if (i->ic_body[i->ic_cnt-5]==0xE8 && !(i->ic_flags&ICF_CODE_FINAL)) res|=2;
  FpReset(cc,i);
  ICFPow(cc,i,1,0x100);
  ie=ex->ie_lst;
  if (ie && ie->type==IET_REL_I32 && ie->rip==0x100+i->ic_cnt-4) res|=4;
  Bts(&cc->opts,OPTf_USE_IMM64);
  FpReset(cc,i);
  ICFPow(cc,i,1,0x200);
  if (ex->ie_lst && ex->ie_lst->next==ie && ex->ie_lst->type==IET_IMM_I64 &&
      ex->ie_lst->rip==0x200+i->ic_cnt-10) res|=8;
  BEqu(&cc->opts,OPTf_USE_IMM64,old);
  QueRem(cc);
  LinkedLstDel(ex->ie_lst);
  ex->ie_lst=NULL;
  cc->htc.hash_table_lst=save;
  cc->htc.glbl_hash_table=glbl;
  cc->flags&=~CCF_AOT_COMPILE;
  HashTableDel(table);
  return res;
}

U0 BackFpProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  U8 *code=MAlloc(132,Fs->code_heap);
  U64 a,b,power;
  F64 expected=Pow(3.0,2.0);
  I64 res=0,x=MDF_IMM+RT_I64,top=Fstsw>>11&7,v=0x4016000000000000;
  COCInit(cc);
  cc->pass=8;
  i->res.type=MDF_REG+RT_F64;
  a=FpSweep(cc,i,TRUE);
  b=FpSweep(cc,i,FALSE);
  FpReset(cc,i);
  ICFCvt(cc,i,0,x,0,-5,FALSE,2,0);
  if (FpRun(cc,i,code)==0xC014000000000000) res|=1;
  ICFCvt2(cc,i,0,x,0,0xBFFC000000000000,TRUE,0);
  if (FpRun(cc,i,code)==-1) res|=2;
  FpArg(&i->arg1,1);
  FpArg(&i->arg2,1);
  ICFUnaryMinus(cc,i,NULL,0);
  if (FpRun(cc,i,code)==0xBFF0000000000000) res|=4;
  ICFOp(cc,i,0xC1DE01DCDC00,NULL,0);
  if (FpRun(cc,i,code)==0x4000000000000000) res|=8;
  i->arg1.disp=v;
  i->arg2.disp=0x4000000000000000;
  ICFMod(cc,i,0);
  if (FpRun(cc,i,code)==0x3FF8000000000000) res|=16;
  ICFCmp(cc,i,CMP_TEMPLATE_GREATER,0);
  if (FpRun(cc,i,code)==1) res|=32;
  i->arg1_type_pointed_to=RT_F64;
  i->arg1.disp=&v;
  ICFModEqu(cc,i,0);
  if (FpRun(cc,i,code)==0x3FF8000000000000 && v==0x3FF8000000000000) res|=64;
  i->arg1.disp=0x4008000000000000;
  ICFPow(cc,i,code,code);
  power=FpRun(cc,i,code);
  if (power==expected(I64)) res|=128;
  if (top==(Fstsw>>11&7)) res|=256;
  if (cc->coc.coc_next_misc->type==CMT_FLOAT_CONSTS) res|=512;
  res|=FpPatches(cc,i)<<10;
  COCDel(cc,&cc->coc);
  Free(code);
  Free(i);
  CmpCtrlDel(cc);
  "Back fp %X %X %X %X DONE\n",res,a,b,power;
}
BackFpProbe;
