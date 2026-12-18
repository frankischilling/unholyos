// Linked integer emission from Terry A. Davis's Compiler/BackB.HC.
#ifaot
import U0 ICPreIncDec(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICPostIncDec(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICDerefPostIncDec(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICAssignPostIncDec(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICCmpAndBranch(CIntermediateCode *i,Bool save,I64 rip,I64 us,I64 is,I64 nus,I64 nis,U8 *buf,I64 rip2);
import U0 ICTestAndBranch(CIntermediateCode *i,I64 rip,I64 is,U8 *buf,I64 rip2);
import U0 ICFlagBranch(CIntermediateCode *i,I64 rip,I64 is,U8 *buf);
#else
extern U0 ICPreIncDec(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICPostIncDec(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICDerefPostIncDec(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICAssignPostIncDec(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICCmpAndBranch(CIntermediateCode *i,Bool save,I64 rip,I64 us,I64 is,I64 nus,I64 nis,U8 *buf,I64 rip2);
extern U0 ICTestAndBranch(CIntermediateCode *i,I64 rip,I64 is,U8 *buf,I64 rip2);
extern U0 ICFlagBranch(CIntermediateCode *i,I64 rip,I64 is,U8 *buf);
#endif

U0 BjReset(CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
}

U0 BjArg(CICArg *a,I64 j)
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

U64 BjHash(CIntermediateCode *i,U64 h)
{
  I64 k;
  h=(h^i->ic_cnt)*0x100000001B3;
  for (k=0;k<i->ic_cnt;k++)
    h=(h^i->ic_body[k])*0x100000001B3;
  return h;
}

I64 BjRun(CIntermediateCode *i,U8 *code)
{
  MemCpy(code,i->ic_body,i->ic_cnt);
  code[i->ic_cnt]=0xC3;
  BjReset(i);
  return Call(code);
}

U64 BjSweep(CIntermediateCode *i,CCodeMisc *lb,Bool step)
{
  U64 h=0xCBF29CE484222325;
  I64 n,j,op;
  U8 *buf;
  for (n=0;n<32;n++)
    for (j=0;j<400;j++) {
      BjReset(i);
      BjArg(&i->arg1,j%20);
      BjArg(&i->arg2,j/20);
      i->res.type=MDF_REG+RT_I64;
      if (step) {
        if (n&1) {
          i->ic_flags|=ICF_BY_VAL;
          if (j%20<10 || j%20==18) BjArg(&i->arg1,10+j%8);
        }
        if (n&2) i->res.type=0;
        i->arg1_type_pointed_to=RT_I64;
        if (j&1) i->arg1_type_pointed_to=RT_U8;
        i->ic_class=cmp.internal_types[RT_I64]+(n>>2&1);
        i->ic_class2=cmp.internal_types[RT_I64]+1;
        if (j&2) i->ic_class2=cmp.internal_types[RT_U8]+1;
        op=0x0003000000FFFE00;
        if (j&4) op=0x052B000000FFFE01;
        if (n<8) ICPreIncDec(i,op,0x700);
        else if (n<16) ICPostIncDec(i,op,0x700);
        else if (n<24) ICDerefPostIncDec(i,op,0x700);
        else ICAssignPostIncDec(i,op,0x700);
      } else {
        buf=NULL;
        if (n&1) buf=0x1000;
        if (n&2) i->ic_flags|=ICF_USE_UNSIGNED;
        if (n&4) i->ic_flags|=ICF_PUSH_CMP;
        if (j&1) i->ic_flags|=ICF_SHORT_JMP;
        lb->flags=0;
        if (j&2) lb->flags=CMF_POP_CMP;
        lb->addr=0x1000+j-200;
        if (n<16)
          ICCmpAndBranch(i,n>>3,0x1000,0x72820F,0x7C8C0F,0x77870F,0x7F8F0F,buf,0x700);
        else if (n<24) ICTestAndBranch(i,0x1000,0x74840F,buf,0x700);
        else ICFlagBranch(i,0x1000,0x75850F,buf);
      }
      h=BjHash(i,h);
    }
  return h;
}

I64 BjBranches(CIntermediateCode *i,CCodeMisc *lb,U8 *code)
{
  I64 n,k,res=0;
  lb->flags=0;
  lb->addr=64;
  for (k=0;k<8;k++) {
    BjReset(i);
    BjArg(&i->arg1,0);
    BjArg(&i->arg2,0);
    i->arg1.disp=k&1;
    i->arg2.disp=1-(k&1);
    if (k&2) i->ic_flags|=ICF_SHORT_JMP;
    if (k&4)
      ICTestAndBranch(i,0,0x74840F,code,code);
    else
      ICCmpAndBranch(i,FALSE,0,0x72820F,0x7C8C0F,0x77870F,0x7F8F0F,code,code);
    n=i->ic_cnt;
    MemCpy(code,i->ic_body,n);
    code[n]=0x31;
    code[n+1]=0xC0;
    code[n+2]=0xC3;
    code[64]=0xB8;
    code[65]=1;
    MemSet(code+66,0,3);
    code[69]=0xC3;
    if (Call(code)==!(k&1)) res|=1<<k;
  }
  return res;
}

U0 BackJumpProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  CCodeMisc *lb=CAlloc(sizeof(CCodeMisc));
  U8 *code=MAlloc(132,Fs->code_heap);
  U64 a,b;
  I64 res,v[3],*p=v,inc=0x0003000000FFFE00,dec=0x052B000000FFFE01;
  i->ic_data=lb;
  i->ic_class=cmp.internal_types[RT_I64];
  a=BjSweep(i,lb,FALSE);
  b=BjSweep(i,lb,TRUE);
  i->ic_class=cmp.internal_types[RT_I64];
  res=BjBranches(i,lb,code);
  BjReset(i);
  i->res.type=MDF_REG+RT_I64;
  i->arg1_type_pointed_to=RT_I64;
  BjArg(&i->arg1,0);
  BjArg(&i->arg2,0);
  i->arg1.disp=v;
  v[0]=33;
  v[1]=42;
  ICPreIncDec(i,inc,0);
  if (BjRun(i,code)==34 && v[0]==34) res|=256;
  ICPostIncDec(i,dec,0);
  if (BjRun(i,code)==34 && v[0]==33) res|=512;
  i->ic_class=cmp.internal_types[RT_I64]+1;
  i->arg1.disp=&p;
  ICPreIncDec(i,inc,0);
  if (BjRun(i,code)==v+1 && p==v+1) res|=1024;
  ICPostIncDec(i,dec,0);
  if (BjRun(i,code)==v+1 && p==v) res|=2048;
  i->ic_class=cmp.internal_types[RT_I64];
  ICDerefPostIncDec(i,inc,0);
  if (BjRun(i,code)==33 && p==v+1) res|=4096;
  ICDerefPostIncDec(i,dec,0);
  if (BjRun(i,code)==42 && p==v) res|=8192;
  i->ic_class2=cmp.internal_types[RT_I64]+1;
  i->arg2.disp=-22;
  ICAssignPostIncDec(i,inc,0);
  if (BjRun(i,code)==-22 && v[0]==-22 && p==v+1) res|=16384;
  i->arg2.disp=99;
  ICAssignPostIncDec(i,dec,0);
  if (BjRun(i,code)==99 && v[1]==99 && p==v) res|=32768;
  Free(code);
  Free(lb);
  Free(i);
  "Back jump %X %X %X DONE\n",res,a,b;
}
BackJumpProbe;
