// Integer instructions from Terry A. Davis's Compiler/BackA.HC.
#ifaot
import U0 ICMul(CIntermediateCode *i,I64 rip);
import U0 ICMulEqu(CIntermediateCode *i,I64 rip);
import U0 ICDiv(CIntermediateCode *i,I64 rip);
import U0 ICDivEqu(CIntermediateCode *i,Bool is_mod,I64 rip);
import U0 ICMod(CIntermediateCode *i,I64 rip);
import U0 ICShift(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 us,I64 is,I64 rip);
import U0 ICShiftEqu(CIntermediateCode *i,U8 pt,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 us,I64 is,I64 rip);
#else
extern U0 ICMul(CIntermediateCode *i,I64 rip);
extern U0 ICMulEqu(CIntermediateCode *i,I64 rip);
extern U0 ICDiv(CIntermediateCode *i,I64 rip);
extern U0 ICDivEqu(CIntermediateCode *i,Bool is_mod,I64 rip);
extern U0 ICMod(CIntermediateCode *i,I64 rip);
extern U0 ICShift(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 us,I64 is,I64 rip);
extern U0 ICShiftEqu(CIntermediateCode *i,U8 pt,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 us,I64 is,I64 rip);
#endif

U64 MulHash(CIntermediateCode *i,Bool equ)
{
  U64 h=0xCBF29CE484222325;
  I64 op,j,k,n,t,r,x=MDF_IMM+RT_I64;
  static I64 values[10]={-0x80000001,-129,-128,-1,0,1,127,128,0x7FFFFFFF,0x80000000};
  for (op=0;op<4;op++)
    for (j=0;j<128;j++)
      for (n=0;n<12;n++) {
        i->ic_cnt=0;
        i->ic_last_start=-1;
        i->ic_flags=ICF_CODE_FINAL;
        if (j&16) i->ic_flags|=ICF_BY_VAL;
        if (j&32) i->ic_flags|=ICF_USE_UNSIGNED;
        i->ic_class=cmp.internal_types[RT_I64+(j>>6)];
        i->arg1_type_pointed_to=RT_I8+((j>>1)&7);
        i->arg1.reg=r=j&15;
        i->arg1.disp=0;
        i->arg1.type=t=MDF_REG+RT_I64;
        if (j&8) {
          i->arg1.type=t=MDF_DISP+i->arg1_type_pointed_to;
          i->arg1.disp=-16;
        }
        i->arg2.type=x;
        i->arg2.reg=0;
        if (n<10)
          i->arg2.disp=values[n];
        else {
          i->arg2.type=MDF_REG+RT_I64;
          i->arg2.reg=9;
          i->arg2.disp=0;
          if (n==11) {
            i->arg2.type=MDF_RIP_DISP32+RT_U16;
            i->arg2.disp=0x1234;
          }
        }
        i->res.type=MDF_REG+RT_I64;
        i->res.reg=(r+7)&15;
        if (j&4) {
          i->res.type=MDF_STK+RT_I64;
          if (equ) i->res.type=RT_I64;
        }
        if (op==0) {
          if (equ) ICMulEqu(i,0x100);
          else {
            if (j&2) {
              SwapU16(&i->arg1.type,&i->arg2.type);
              SwapU16(&i->arg1.reg,&i->arg2.reg);
              SwapI64(&i->arg1.disp,&i->arg2.disp);
            }
            ICMul(i,0x100);
          }
        } else if (op<3) {
          if (equ) ICDivEqu(i,op==2,0x100);
          else if (op==1) ICDiv(i,0x100);
          else ICMod(i,0x100);
        } else if (equ)
          ICShiftEqu(i,i->arg1_type_pointed_to,i->res.type,i->res.reg,0,t,r,
            i->arg1.disp,i->arg2.type,i->arg2.reg,i->arg2.disp,
            0xE8D1E8D3E8C1,0xF8D1F8D3F8C1,0x100);
        else
          ICShift(i,i->res.type,i->res.reg,0,t,r,i->arg1.disp,
            i->arg2.type,i->arg2.reg,i->arg2.disp,
            0xE8D1E8D3E8C1,0xF8D1F8D3F8C1,0x100);
        h=(h^i->ic_cnt)*0x100000001B3;
        for (k=0;k<i->ic_cnt;k++)
          h=(h^i->ic_body[k])*0x100000001B3;
      }
  return h;
}

I64 MulRun(CIntermediateCode *i,U8 *code)
{
  I64 n=i->ic_cnt;
  MemCpy(code,i->ic_body,n);
  code[n]=0xC3;
  i->ic_last_start=-1;
  i->ic_cnt=0;
  return Call(code);
}

U0 BackMulProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  U8 *code=MAlloc(132,Fs->code_heap);
  I64 r=MDF_REG+RT_I64,x=MDF_IMM+RT_I64,res=0,v=-43;
  U64 a,b;
  i->ic_last_start=-1;
  i->ic_class=cmp.internal_types[RT_I64];
  i->arg1.type=i->arg2.type=x;
  i->arg1.disp=-43;
  i->arg2.disp=5;
  i->res.type=r;
  ICMul(i,0);
  if (MulRun(i,code)==-215) res|=1;
  ICDiv(i,0);
  if (MulRun(i,code)==-8) res|=2;
  ICMod(i,0);
  if (MulRun(i,code)==-3) res|=4;
  ICShift(i,r,0,0,x,0,-43,x,0,1,0xE8D1E8D3E8C1,0xF8D1F8D3F8C1,0);
  if (MulRun(i,code)==-22) res|=8;
  i->arg1.disp=&v;
  i->arg1_type_pointed_to=RT_I64;
  ICMulEqu(i,0);
  if (MulRun(i,code)==-215 && v==-215) res|=16;
  i->arg2.disp=6;
  ICDivEqu(i,FALSE,0);
  if (MulRun(i,code)==-35 && v==-35) res|=32;
  ICDivEqu(i,TRUE,0);
  if (MulRun(i,code)==-5 && v==-5) res|=64;
  ICShiftEqu(i,RT_I64,r,0,0,x,0,&v,x,0,3,0xE0D1E0D3E0C1,0xE0D1E0D3E0C1,0);
  if (MulRun(i,code)==-40 && v==-40) res|=128;
  a=MulHash(i,FALSE);
  b=MulHash(i,TRUE);
  Free(code);
  Free(i);
  "Back mul %X %X %X DONE\n",res,a,b;
}
BackMulProbe;
