// Floating-point emission from Terry A. Davis's Compiler/BackFB.HC.
#ifaot
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import U0 ICFOpEqu(CCmpCtrl *cc,CIntermediateCode *i,I64 op,U8 *buf,I64 rip);
import U0 ICFPreIncDec(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
import U0 ICFPostIncDec(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
import U0 ICFTemplateFun(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
import U0 ICFMul(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
import U0 ICFDiv(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
import U0 ICFAdd(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
import U0 ICFSub(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
#else
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 ICFOpEqu(CCmpCtrl *cc,CIntermediateCode *i,I64 op,U8 *buf,I64 rip);
extern U0 ICFPreIncDec(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICFPostIncDec(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICFTemplateFun(CCmpCtrl *cc,CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICFMul(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
extern U0 ICFDiv(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
extern U0 ICFAdd(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
extern U0 ICFSub(CCmpCtrl *cc,CIntermediateCode *i,U8 *buf,I64 rip);
#endif

U0 EquReset(CCmpCtrl *cc,CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
  cc->cur_ic_float_op_num=0;
}

U0 EquArg(CICArg *a,I64 j)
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

U64 EquSweep(CCmpCtrl *cc,CIntermediateCode *i,Bool assign)
{
  U64 h=0xCBF29CE484222325;
  I64 j,k,n,op;
  static I64 ops[4]={0xC1DE01DCDC00,0xE9DE01DCDC04,0xC9DE01DCDC01,0xF9DE01DCDC06};
  for (n=0;n<16;n++)
    for (j=0;j<49;j++)
      for (op=0;op<4;op++) {
        EquReset(cc,i);
        EquArg(&i->arg1,j%7);
        EquArg(&i->arg2,j/7);
        i->res.type=MDF_REG+RT_F64;
        if (n&1) i->ic_flags|=1<<ICf_DONT_PUSH_FLOAT0;
        if (assign) {
          i->arg1_type_pointed_to=RT_F64;
          if (n&2) i->arg1_type_pointed_to=RT_I16;
          if (n&4) i->res.type=0;
          if (n&8) {
            i->ic_flags|=ICF_BY_VAL;
            if (j%7<3) EquArg(&i->arg1,3+j%7);
          }
          ICFOpEqu(cc,i,ops[op],0x300,0x100);
        } else {
          if (n&2) i->ic_flags|=1<<ICf_DONT_POP_FLOAT0;
          if (n&4) i->ic_flags|=ICF_ALT_TEMPLATE;
          if (n&8) {
            if (!op) ICFPreIncDec(cc,i,CMP_TEMPLATE_INC,0x100);
            else if (op==1) ICFPostIncDec(cc,i,CMP_TEMPLATE_DEC,0x100);
            else ICFTemplateFun(cc,i,CMP_TEMPLATE_SQR+j%7,0x100);
          } else if (!op) ICFAdd(cc,i,0x300,0x100);
          else if (op==1) ICFSub(cc,i,0x300,0x100);
          else if (op==2) ICFMul(cc,i,0x300,0x100);
          else ICFDiv(cc,i,0x300,0x100);
        }
        h=(h^i->ic_cnt)*0x100000001B3;
        for (k=0;k<i->ic_cnt;k++)
          h=(h^i->ic_body[k])*0x100000001B3;
      }
  return h;
}

I64 EquRun(CCmpCtrl *cc,CIntermediateCode *i,U8 *code)
{
  MemCpy(code,i->ic_body,i->ic_cnt);
  code[i->ic_cnt]=0xC3;
  EquReset(cc,i);
  return Call(code);
}

U0 BackEquProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  U8 *code=MAlloc(132,Fs->code_heap);
  U64 a,b;
  I64 res=0,top=Fstsw>>11&7,v=0x4008000000000000;
  I64 one=0x3FF0000000000000,two=0x4000000000000000;
  COCInit(cc);
  cc->pass=8;
  a=EquSweep(cc,i,TRUE);
  b=EquSweep(cc,i,FALSE);
  EquReset(cc,i);
  i->arg1_type_pointed_to=RT_F64;
  EquArg(&i->arg1,0);
  EquArg(&i->arg2,1);
  i->arg1.disp=&v;
  ICFPreIncDec(cc,i,CMP_TEMPLATE_DEC,0);
  if (EquRun(cc,i,code)==two && v==two) res|=1;
  ICFPostIncDec(cc,i,CMP_TEMPLATE_INC,0);
  if (EquRun(cc,i,code)==two && v==0x4008000000000000) res|=2;
  ICFOpEqu(cc,i,0xE9DE01DCDC04,NULL,0);
  EquRun(cc,i,code);
  if (v==two) res|=4;
  ICFOpEqu(cc,i,0xC1DE01DCDC00,NULL,0);
  EquRun(cc,i,code);
  if (v==0x4008000000000000) res|=8;
  v=-4;
  i->arg1_type_pointed_to=RT_I64;
  ICFOpEqu(cc,i,0xC1DE01DCDC00,NULL,0);
  if (EquRun(cc,i,code)==-3 && v==-3) res|=16;
  i->arg1.disp=two;
  ICFTemplateFun(cc,i,CMP_TEMPLATE_SQR,0);
  if (EquRun(cc,i,code)==0x4010000000000000) res|=32;
  ICFMul(cc,i,NULL,0);
  if (EquRun(cc,i,code)==two) res|=64;
  ICFDiv(cc,i,NULL,0);
  if (EquRun(cc,i,code)==two) res|=128;
  i->arg2.disp=0;
  ICFAdd(cc,i,NULL,0);
  if (EquRun(cc,i,code)==two) res|=256;
  ICFSub(cc,i,NULL,0);
  if (EquRun(cc,i,code)==two) res|=512;
  i->arg1.disp=one;
  i->arg2.disp=one;
  ICFAdd(cc,i,NULL,0);
  if (EquRun(cc,i,code)==two) res|=1024;
  ICFSub(cc,i,NULL,0);
  if (!EquRun(cc,i,code)) res|=2048;
  if (top==(Fstsw>>11&7)) res|=4096;
  COCDel(cc,&cc->coc);
  Free(code);
  Free(i);
  CmpCtrlDel(cc);
  "Back equ %X %X %X DONE\n",res,a,b;
}
BackEquProbe;
