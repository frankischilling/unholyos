// Terry A. Davis's Compiler/OptPass012.HC and BackA.HC, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c
_intern 0x6F I64i ImmAcc();
I64i imm_slot,imm_calls;

I64i ImmReg(I64i reg R11 x)
{
  asm { MOV EAX,71 }
  x%=8;
  return ImmAcc+x;
}

I64i ImmFrame(I64i noreg x)
{
  asm { MOV EAX,72 }
  x%=256;
  return ImmAcc+x;
}

I64i ImmGlobal()
{
  asm { MOV EAX,73 }
  imm_slot%=16;
  return ImmAcc;
}

I64i ImmIndex(I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EAX,74 }
  p[i]%=64;
  return ImmAcc;
}

I64i ImmPtr(I64i reg RDI *p)
{
  asm { MOV EAX,75 }
  *p%=8;
  return ImmAcc;
}

I64i ImmOne(I64i reg RSI x)
{
  asm { MOV EAX,76 }
  x%=1;
  return ImmAcc+x;
}

I64i ImmHigh(U64i reg R10 x)
{
  asm { MOV EAX,77 }
  x%=0x8000000000000000;
  return ImmAcc+x;
}

I64i ImmByte(I8i reg RDI *p) {return *p%=256;}
I64i ImmDisp(I8i reg RDI *p) {return p[1]%=256;}
I64i ImmWide(I64i reg RDI *p) {return *p%=0x100000000;}
I64i ImmParam(I64i reg R11 x) {return x%=8;}
I64i ImmPlus(I64i reg R11 x) {return x+=23;}
I64i ImmMinus(I64i reg R11 x) {return x-=23;}
I64i ImmBits(I64i reg RSI x) {return x^=1;}
I8i *ImmCount()
{
  imm_calls++;
  return &imm_slot;
}

I64i ImmCall() {return *ImmCount()%=256;}

I64i ImmNegative(I64i reg RDI x)
{
  asm { MOV ECX,78 }
  x-=2;
  asm { MOV RAX,RCX }
  return ImmAcc+x;
}

I64i ImmBigFrame(I64i noreg x)
{
  asm { MOV ECX,83 }
  x%=0x100000000;
  asm { MOV RAX,RCX }
  return ImmAcc+x;
}

I64i ImmBigGlobal()
{
  asm { MOV ECX,84 }
  imm_slot+=0x100000002;
  asm { MOV RAX,RCX }
  return ImmAcc;
}

I64i ImmBigSub(I64i reg RDI *p)
{
  p[1]-=0x100000003;
  return ImmAcc;
}

I64i ImmBigOr(I64i noreg x) {return x|=0x300000000;}
I64i ImmBigXor(I64i reg R11 x) {return x^=0x300000000;}

I64i ImmPost(I64i reg RDI *p)
{
  I64i reg RSI n=51;
  n=*p++%=16;
  asm { SUB RSI,RSP }
  return n+*p;
}

I64i ImmPtrMask(I64i reg RDI *p)
{
  asm { MOV EAX,85 }
  *p%=256;
  return ImmAcc;
}

I64i ImmSigned(I64i noreg x) {return x%=7;}

// OptPass6 gives the update the destination of the discarded assignment.
// The compiler's RDI selects a register in the generated function.
I64i ImmKeep(I64i reg RDI *p,I64i reg RSI v)
{
  I64i reg R10 n=52;
  n=*p%=64;
  return n==v;
}

I64i ImmKeepFrame(I64i reg RDI *p)
{
  I64i noreg n=53;
  n=*p&=127;
  return n==p;
}

I64i ImmKeepGlobal(I64i reg RDI *p)
{
  imm_slot=54;
  asm { MOV ECX,91 }
  imm_slot=*p^=6;
  return imm_slot;
}

I64i ImmKeepOr(I64i reg RDI *p,I64i reg RSI v)
{
  I64i reg R10 n=55;
  n=*p|=6;
  return n==v;
}

I64i ImmKeepCall()
{
  I64i reg R10 n=56;
  n=*ImmCount()%=16;
  asm { SUB R10,RSP }
  return n;
}

I64i ImmKeepWide(I64i reg RDI *p)
{
  I64i reg RSI n=57;
  n=*p%=256;
  return n;
}

I64i ImmKeepDisp(I64i reg RDI *p)
{
  I64i reg RSI n=58;
  n=p[1]%=8;
  return n;
}

I64i ImmKeepStack(I64i noreg *p)
{
  I64i reg RSI n=59;
  n=*p%=8;
  return n;
}

public I64i ImmUpdateCheck()
{
  I64i noreg a[2];
  I64i res=0;
  if (ImmReg(-9)==78) res|=1;
  if (ImmFrame(-2)==326) res|=2;
  imm_slot=-3;
  if (ImmGlobal==73 && imm_slot==13) res|=4;
  a[0]=99;
  a[1]=-5;
  if (ImmIndex(a,1)==74 && a[1]==59 && a[0]==99) res|=8;
  if (ImmPtr(a)==75 && a[0]==3) res|=16;
  if (ImmOne(127)==76) res|=32;
  if (ImmHigh(0x8000000000000005)==82) res|=64;
  a[0]=0xABFEFF;
  if (ImmByte(a)==255 && a[0]==0xABFEFF) res|=128;
  if (ImmDisp(a)==-2 && a[0]==0xABFEFF) res|=256;
  a[0]=-2;
  if (ImmWide(a)==0xFFFFFFFE && a[0]==0xFFFFFFFE) res|=512;
  asm { MOV ECX,80 }
  if (ImmParam(-4)==4) {
    asm { MOV RAX,RCX }
    if (ImmAcc==80) res|=1024;
  }
  asm { MOV ECX,81 }
  if (ImmPlus(5)==28) {
    asm { MOV RAX,RCX }
    if (ImmAcc==81) res|=2048;
  }
  asm { MOV ECX,82 }
  if (ImmMinus(5)==-18) {
    asm { MOV RAX,RCX }
    if (ImmAcc==82) res|=4096;
  }
  if (ImmBits(0x100000002)==0x100000003) res|=8192;
  imm_slot=0xABFE;
  imm_calls=0;
  if (ImmCall==254 && imm_calls==1 && imm_slot==0xABFE) res|=16384;
  if (ImmNegative(3)==79) res|=32768;
  if (ImmBigFrame(0x123400000005)==88) res|=0x10000;
  imm_slot=5;
  if (ImmBigGlobal==84 && imm_slot==0x100000007) res|=0x20000;
  a[1]=0x200000009;
  if (ImmBigSub(a)==0x100000006 && a[1]==0x100000006) res|=0x40000;
  if (ImmBigOr(7)==0x300000007) res|=0x80000;
  if (ImmBigXor(0x100000007)==0x200000007) res|=0x100000;
  a[0]=-2;
  a[1]=23;
  if (ImmPost(a)==23 && a[0]==14 && a[1]==23) res|=0x200000;
  a[0]=-4;
  if (ImmPtrMask(a)==252 && a[0]==252) res|=0x400000;
  if (ImmSigned(-53)==-4) res|=0x800000;
  a[0]=69;
  if (ImmKeep(a,90) && a[0]==5) res|=0x1000000;
  a[0]=-3;
  if (ImmKeepFrame(a)==1 && a[0]==125) res|=0x2000000;
  if (ImmKeepGlobal(a)==91 && a[0]==123) res|=0x4000000;
  a[0]=8;
  if (ImmKeepOr(a,92) && a[0]==14) res|=0x8000000;
  imm_calls=0;
  imm_slot=0xABFE;
  if (!ImmKeepCall && imm_calls==1 && imm_slot==0xAB0E) res|=0x10000000;
  a[0]=-2;
  if (ImmKeepWide(a)==254 && a[0]==254) res|=0x20000000;
  a[1]=11;
  if (ImmKeepDisp(a)==3 && a[1]==3) res|=0x40000000;
  a[0]=25;
  if (ImmKeepStack(a)==1 && a[0]==1) res|=0x80000000;
  return res;
}

#ifjit
I64 ImmCaller(CIntermediateCode noreg *i,I64 reg RDI n)
{
  U0 (*emit)(CIntermediateCode *i,U8 pt,
        CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,
        CICType t3,I64 r3,I64 d3,I64 op,I64 rip);
  CHash *entry=HashFind("ICAddSubEctEqu",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return -1;
  emit=HashVal(entry);
  i->ic_cnt=0;
  i->ic_last_start=-1;
  i->ic_flags=ICF_RES_NOT_USED;
  (*emit)(i,RT_I64,MDF_REG+RT_I64,0,0,MDF_REG+RT_I64,7,0,
        MDF_IMM+RT_I64,0,7,0x210425240423,0);
  return n;
}

U0 ImmUpdateProbe()
{
  I64 result=ImmUpdateCheck,loaded=0,caller=0;
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  U8 *source="::/ImmediateUpdateProbe.HC",*module="B:/ImmUp.BIN.Z";
  CHash *entry;
  if (ImmCaller(i,1)==1 && i->ic_cnt==7 &&
      !MemCmp(i->ic_body,"\x48\x83\x27\x07\x48\x8B\xC1",7)) caller|=1;
  if (ImmCaller(i,11)==11 && i->ic_cnt==7 &&
      !MemCmp(i->ic_body,"\x48\x83\x27\x07\x49\x8B\xC3",7)) caller|=2;
  Free(i);
  if (!FileFind(source)) source="B:/ImmediateUpdateProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("ImmUpdateCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Immediate updates %X %X %X DONE\n",result,loaded,caller;
}
ImmUpdateProbe;
#endif
