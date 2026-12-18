// Linked integer emission from Terry A. Davis's Compiler/BackB.HC.
#ifaot
import U0 ICUnaries(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICNot(CIntermediateCode *i,I64 rip);
import U0 ICAndAnd(CIntermediateCode *i,I64 rip);
import U0 ICOrOr(CIntermediateCode *i,I64 rip);
import U0 ICXorXor(CIntermediateCode *i,I64 rip);
import U0 ICCmp(CIntermediateCode *i,I64 us,I64 is,I64 rip);
import U0 ICBitOps(CIntermediateCode *i,CICArg *a,CICArg *b,CIntermediateCode *next,I64 op,I64 imm,I64 rip);
import U0 ICToUpper(CIntermediateCode *i,I64 rip);
import U0 ICToI64(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
import U0 ICToF64(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
import U0 ICToBool(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
#else
extern U0 ICUnaries(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICNot(CIntermediateCode *i,I64 rip);
extern U0 ICAndAnd(CIntermediateCode *i,I64 rip);
extern U0 ICOrOr(CIntermediateCode *i,I64 rip);
extern U0 ICXorXor(CIntermediateCode *i,I64 rip);
extern U0 ICCmp(CIntermediateCode *i,I64 us,I64 is,I64 rip);
extern U0 ICBitOps(CIntermediateCode *i,CICArg *a,CICArg *b,CIntermediateCode *next,I64 op,I64 imm,I64 rip);
extern U0 ICToUpper(CIntermediateCode *i,I64 rip);
extern U0 ICToI64(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
extern U0 ICToF64(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
extern U0 ICToBool(CCmpCtrl *cc,CIntermediateCode *i,I64 rip);
#endif

U0 BlReset(CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
}

U0 BlArg(CICArg *a,I64 j)
{
  static I64 vals[10]={0,1,-129,127,128,0x100000002,31,32,63,64};
  a->reg=0;
  a->disp=0;
  a->type=MDF_IMM+RT_I64;
  if (j<10) a->disp=vals[j];
  else if (j<13) {
    a->type=MDF_REG+RT_I64;
    if (j==11) a->reg=6;
    if (j==12) a->reg=12;
  } else if (j<16) {
    a->type=MDF_DISP+RT_I64;
    a->reg=13;
    if (j==14) a->disp=-8;
    if (j==15) a->disp=999;
  } else if (j==16) {
    a->type=MDF_SIB+RT_U8;
    a->reg=0x2105;
    a->disp=12;
  } else if (j==17) {
    a->type=MDF_RIP_DISP32+RT_U8;
    a->disp=0x1553;
  } else if (j==18) a->type=MDF_STK+RT_I64;
  else {
    a->type=MDF_DISP+RT_I16;
    a->reg=5;
    a->disp=-8;
  }
}

U64 BlHash(CIntermediateCode *i,U64 h)
{
  I64 k;
  h=(h^i->ic_cnt)*0x100000001B3;
  for (k=0;k<i->ic_cnt;k++)
    h=(h^i->ic_body[k])*0x100000001B3;
  return h;
}

I64 BlRun(CIntermediateCode *i,U8 *code)
{
  MemCpy(code,i->ic_body,i->ic_cnt);
  code[i->ic_cnt]=0xC3;
  BlReset(i);
  return Call(code);
}

U64 BlSweep(CCmpCtrl *cc,CIntermediateCode *i,CIntermediateCode *next,Bool bits)
{
  I64 n,j;
  U64 h=0xCBF29CE484222325;
  for (n=0;n<16;n++)
    for (j=0;j<400;j++) {
      BlReset(i);
      BlArg(&i->arg1,j%20);
      BlArg(&i->arg2,j/20);
      cc->cur_ic_float_op_num=0;
      if (bits) {
        next->ic_flags=0;
        if (n&1) next->ic_flags=ICF_RES_NOT_USED;
        if (n&2) i->ic_flags|=ICF_BY_VAL;
        if (n&4) i->ic_flags|=ICF_LOCK;
        if (n&8) i->res.type=0;
        else i->res.type=MDF_REG+RT_I64;
        ICBitOps(i,&i->arg1,&i->arg2,next,0xA30F+((j&3)<<11),0x20BA0F+((j&3)<<19),0x500);
      } else if (n<8) {
        if (n&1) i->ic_flags|=ICF_POP_CMP;
        if (n&2) i->ic_flags|=ICF_PUSH_CMP;
        if (n&4) i->ic_flags|=ICF_USE_UNSIGNED;
        ICCmp(i,0x73,0x7D,0x500);
      } else if (n==8) ICUnaries(i,0xF7F603,0x500);
      else if (n==9) ICNot(i,0x500);
      else if (n==10) ICAndAnd(i,0x500);
      else if (n==11) ICOrOr(i,0x500);
      else if (n==12) ICXorXor(i,0x500);
      else if (n==13) ICToBool(cc,i,0x500);
      else if (n==14) ICToF64(cc,i,0x500);
      else ICToI64(cc,i,0x500);
      h=BlHash(i,h);
    }
  return h;
}

U0 BackLogicProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode)),*next=CAlloc(sizeof(CIntermediateCode));
  U8 *code=MAlloc(132,Fs->code_heap);
  I64 res=0,v=8,top=Fstsw>>11&7;
  U64 a,b;
  cc->pass=8;
  i->ic_class=cmp.internal_types[RT_I64];
  i->res.type=MDF_REG+RT_I64;
  a=BlSweep(cc,i,next,FALSE);
  b=BlSweep(cc,i,next,TRUE);
  i->res.type=MDF_REG+RT_I64;
  BlReset(i);
  BlArg(&i->arg1,1);
  BlArg(&i->arg2,0);
  ICUnaries(i,0xF7F603,0);
  if (BlRun(i,code)==-1) res|=1;
  ICUnaries(i,0xF7F602,0);
  if (BlRun(i,code)==-2) res|=2;
  ICNot(i,0);
  if (!BlRun(i,code)) res|=4;
  ICAndAnd(i,0);
  if (!BlRun(i,code)) res|=8;
  ICOrOr(i,0);
  if (BlRun(i,code)==1) res|=16;
  ICXorXor(i,0);
  if (BlRun(i,code)==1) res|=32;
  i->arg1.disp=-8;
  ICCmp(i,0x73,0x7D,0);
  if (BlRun(i,code)==1) res|=64;
  i->ic_flags|=ICF_USE_UNSIGNED;
  ICCmp(i,0x73,0x7D,0);
  if (!BlRun(i,code)) res|=128;
  i->arg1.disp='p';
  ICToUpper(i,0);
  if (BlRun(i,code)=='P') res|=256;
  ICToBool(cc,i,0);
  if (BlRun(i,code)==1) res|=512;
  cc->cur_ic_float_op_num=0;
  i->arg1.disp=-2;
  ICToF64(cc,i,0);
  if (BlRun(i,code)==0xC000000000000000) res|=1024;
  i->arg1.disp=0x4006000000000000;
  ICToI64(cc,i,0);
  if (BlRun(i,code)==2) res|=2048;
  next->ic_flags=0;
  i->arg1.disp=3;
  i->arg2.disp=&v;
  ICBitOps(i,&i->arg1,&i->arg2,next,0xA30F,0x20BA0F,0);
  if (BlRun(i,code)==1 && v==8) res|=4096;
  i->ic_flags|=ICF_LOCK;
  ICBitOps(i,&i->arg1,&i->arg2,next,0xB30F,0x30BA0F,0);
  if (BlRun(i,code)==1 && !v) res|=8192;
  i->arg1.disp=40;
  ICBitOps(i,&i->arg1,&i->arg2,next,0xAB0F,0x28BA0F,0);
  if (!BlRun(i,code) && v==1<<40) res|=16384;
  if (top==(Fstsw>>11&7)) res|=32768;
  Free(next);
  Free(i);
  Free(code);
  CmpCtrlDel(cc);
  "Back logic %X %X %X DONE\n",res,a,b;
}
BackLogicProbe;
