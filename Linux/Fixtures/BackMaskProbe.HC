// Linked integer emission from Terry A. Davis's Compiler/BackC.HC.
#ifaot
import U0 ICAndBranch(CIntermediateCode *i,I64 rip,I64 op,U8 *buf,I64 rip2);
import U0 ICBrBitOps(CIntermediateCode *i,I64 rip,I64 op,I64 imm,I64 cond,U8 *buf,I64 rip2);
import U0 ICAssign(CIntermediateCode *i,I64 rip);
import U0 ICAndEqu(CIntermediateCode *i,I64 rip);
import U0 ICOrEqu(CIntermediateCode *i,I64 rip);
import U0 ICXorEqu(CIntermediateCode *i,I64 rip);
#else
extern U0 ICAndBranch(CIntermediateCode *i,I64 rip,I64 op,U8 *buf,I64 rip2);
extern U0 ICBrBitOps(CIntermediateCode *i,I64 rip,I64 op,I64 imm,I64 cond,U8 *buf,I64 rip2);
extern U0 ICAssign(CIntermediateCode *i,I64 rip);
extern U0 ICAndEqu(CIntermediateCode *i,I64 rip);
extern U0 ICOrEqu(CIntermediateCode *i,I64 rip);
extern U0 ICXorEqu(CIntermediateCode *i,I64 rip);
#endif

U0 BmReset(CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
}

U0 BmArg(CICArg *a,I64 j)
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

U64 BmHash(CIntermediateCode *i,U64 h)
{
  I64 k;
  h=(h^i->ic_cnt)*0x100000001B3;
  for (k=0;k<i->ic_cnt;k++)
    h=(h^i->ic_body[k])*0x100000001B3;
  return h;
}

I64 BmRun(CIntermediateCode *i,U8 *code)
{
  MemCpy(code,i->ic_body,i->ic_cnt);
  code[i->ic_cnt]=0xC3;
  BmReset(i);
  return Call(code);
}

U64 BmSweep(CIntermediateCode *i,CCodeMisc *lb,Bool bits)
{
  I64 j,n,op;
  U8 *buf;
  U64 h=0xCBF29CE484222325;
  for (n=0;n<32;n++)
    for (j=0;j<400;j++) {
      BmReset(i);
      BmArg(&i->arg1,j%20);
      BmArg(&i->arg2,j/20);
      if (n&1) i->ic_flags|=ICF_BY_VAL;
      if (n&2) i->ic_flags|=ICF_LOCK;
      if (bits) {
        buf=NULL;
        if (n&4) buf=0x600;
        if (n&8) i->ic_flags|=ICF_SWAP;
        if (j&1) i->ic_flags|=ICF_SHORT_JMP;
        lb->addr=0x500+j-200;
        lb->flags=0;
        if (j&2) lb->flags=CMF_POP_CMP;
        if (n&16) ICAndBranch(i,0x500,0x74840F,buf,0x700);
        else {
          op=j&3;
          ICBrBitOps(i,0x500,0xA30F+(op<<11),0x20BA0F+(op<<19),0x72820F,buf,0x700);
        }
      } else {
        if (n&1 && (j%20<10 || j%20==18)) BmArg(&i->arg1,10+j%8);
        i->res.type=MDF_REG+RT_I64;
        if (n&4) {
          i->ic_flags|=ICF_RES_NOT_USED;
          i->res.type=0;
        }
        i->arg1_type_pointed_to=RT_I64;
        if (n&8) i->arg1_type_pointed_to=RT_U8;
        if (n<8) ICAssign(i,0x700);
        else if (n<16) ICAndEqu(i,0x700);
        else if (n<24) ICOrEqu(i,0x700);
        else ICXorEqu(i,0x700);
      }
      h=BmHash(i,h);
    }
  return h;
}

I64 BmRunBranch(CIntermediateCode *i,U8 *code)
{
  I64 n=i->ic_cnt;
  MemCpy(code,i->ic_body,n);
  code[n]=0x31;
  code[n+1]=0xC0;
  code[n+2]=0xC3;
  code[64]=0xB8;
  code[65]=1;
  MemSet(code+66,0,3);
  code[69]=0xC3;
  BmReset(i);
  return Call(code);
}

U0 BackMaskProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode)),*prev=CAlloc(sizeof(CIntermediateCode));
  CCodeMisc *lb=CAlloc(sizeof(CCodeMisc));
  U8 *code=MAlloc(132,Fs->code_heap);
  I64 res=0,v=17;
  U64 a,b;
  i->ic_data=lb;
  a=BmSweep(i,lb,TRUE);
  b=BmSweep(i,lb,FALSE);
  BmReset(i);
  lb->flags=0;
  lb->addr=64;
  BmArg(&i->arg1,0);
  BmArg(&i->arg2,1);
  i->arg1.disp=0x82;
  ICAndBranch(i,0,0x74840F,NULL,0);
  if (!(i->ic_flags&ICF_SHORT_JMP) && i->ic_body[i->ic_cnt-6]==0x0F) res|=8192;
  if (BmRunBranch(i,code)) res|=1;
  i->arg2.disp=128;
  i->ic_flags|=ICF_SHORT_JMP;
  ICAndBranch(i,0,0x74840F,NULL,0);
  if (i->ic_body[i->ic_cnt-2]==0x74) res|=16384;
  if (!BmRunBranch(i,code)) res|=2;
  i->arg2.disp=&v;
  i->arg1.disp=4;
  ICBrBitOps(i,0,0xA30F,0x20BA0F,0x72820F,code,code);
  if (BmRunBranch(i,code)) res|=4;
  ICBrBitOps(i,0,0xB30F,0x30BA0F,0x72820F,code,code);
  if (BmRunBranch(i,code) && v==1) res|=8;
  i->arg1.disp=&v;
  i->arg1_type_pointed_to=RT_I64;
  i->arg2.disp=21;
  i->res.type=MDF_REG+RT_I64;
  ICAssign(i,0);
  if (BmRun(i,code)==21 && v==21) res|=16;
  i->res.type=0;
  i->ic_flags|=ICF_RES_NOT_USED;
  i->arg2.disp=~4;
  ICAndEqu(i,0);
  if (i->arg2.disp==2) res|=32;
  BmRun(i,code);
  if (v==17) res|=64;
  i->ic_flags|=ICF_RES_NOT_USED;
  i->arg2.disp=1<<40;
  ICOrEqu(i,0);
  if (i->arg2.disp==40) res|=128;
  BmRun(i,code);
  if (v==0x10000000011) res|=256;
  i->ic_flags|=ICF_RES_NOT_USED;
  i->arg2.disp=1<<40;
  ICXorEqu(i,0);
  if (i->arg2.disp==40) res|=512;
  BmRun(i,code);
  if (v==17) res|=1024;
  i->ic_code=IC_ASSIGN;
  i->last=prev;
  prev->ic_code=IC_ADD_CONST;
  prev->ic_data=42;
  prev->ic_last_start=-1;
  prev->arg1.type=prev->res.type=i->arg1.type=MDF_REG+RT_I64;
  prev->arg1.reg=prev->res.reg=i->arg1.reg=9;
  i->arg2.disp=7;
  ICAssign(i,0);
  if (prev->ic_code==IC_NOP1 && i->arg1.disp==42) res|=2048;
  if (i->ic_flags&ICF_DONT_RESTORE && !(i->ic_flags&ICF_CODE_FINAL)) res|=4096;
  Free(code);
  Free(lb);
  Free(prev);
  Free(i);
  "Back mask %X %X %X DONE\n",res,a,b;
}
BackMaskProbe;
