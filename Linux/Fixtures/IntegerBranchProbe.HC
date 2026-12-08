I64 BranchSigned(I64 x,I64 y)
{
  if (x<y) return 1;
  if (x>y) return 2;
  return 3;
}

I64 BranchUnsigned(U64 x,U64 y)
{
  if (x<y) return 1;
  if (x>y) return 2;
  return 3;
}

I64 BranchEqual(I64 x,I64 y)
{
  if (x==y) return 1;
  if (x!=y) return 2;
  return 3;
}

I64 BranchNegated(I64 x)
{
  if (!(x<=-129)) return 1;
  if (!!(x>=-129)) return 2;
  return 3;
}

I64 BranchPositive(U64 x)
{
  I64 n=0;
  do {
    n++;
  } while (--x>0);
  return n;
}

I64 branch_trace=0;
I64 BranchVisit(I64 x)
{
  branch_trace=branch_trace*10+x;
  return x;
}

I64 BranchBothCalls()
{
  branch_trace=0;
  if (BranchVisit(1)<BranchVisit(2)) return branch_trace;
  return 99;
}

I64 BranchMutate(I64 noreg x)
{
  if (x++<x) return x;
  return 99;
}

I64 BranchFlags(I64 noreg x,I64 noreg y)
{
  if (x<y) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchLeftImmediate(I64 noreg x)
{
  if (0<x) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchWideImmediate(I64 noreg x)
{
  if (0x100000000<x) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchNarrow(I8 noreg x)
{
  if (x<200) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchWord(I16 noreg x)
{
  if (x<40000) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchDWord(I32 noreg x)
{
  if (x<1) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchMaskByte(I64 noreg x)
{
  if (x&0x80) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchMaskWord(I64 noreg x)
{
  if (x&0x8001) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchMaskDWord(I64 noreg x)
{
  if (x&0x80000000) return GetRFlags&1;
  return (GetRFlags&1)|0x1000;
}

I64 BranchMaskRAX(I64 noreg x)
{
  SetRAX(83);
  if (0x80000000&x) return GetRAX;
  return 0;
}

I64 BranchMaskQWord(I64 noreg x)
{
  if (x&0x8000000000000000) return GetRFlags&1;
  return (GetRFlags&1)|0x1000;
}

I64 BranchMaskWideTest(I64 noreg x)
{
  if (x&0x80000001) return GetRFlags&0x8C1;
  return (GetRFlags&0x8C1)|0x1000;
}

I64 BranchMixedMemory(I64 noreg x,I32 noreg y)
{
  if (x!=y) return GetRAX;
  return GetRAX+1;
}

I64 BranchByteMemory(U8 noreg x)
{
  SetRAX(0x1357);
  if (x) return GetRAX;
  return GetRAX+1;
}

I64 BranchReturnOne(I64 noreg x,I64 noreg y)
{
  return 1;
}

I64 BranchReturnFlags()
{
  asm {STC};
  BranchReturnOne(0,0);
  return GetRFlags&0x8C1;
}

I64 branch_rip_word=42000,branch_rip_array[2]={-8,42};
U16 branch_rip_half=1200;
U8 branch_rip_byte=0x80;
U32 branch_rip_bits=1<<17;

I64 BranchRipRight(I64 noreg x)
{
  asm {MOV RCX,0x1357};
  if (x<branch_rip_word) {
    asm {MOV RAX,RCX};
    return GetRAX;
  }
  return 0;
}

I64 BranchRipLeft(I64 reg RSI x)
{
  SetRAX(0x1357);
  if (branch_rip_word>x) return GetRAX;
  return 0;
}

I64 BranchRipImmediate()
{
  I64 noreg bits=0;
  SetRAX(0x1357);
  if (branch_rip_word==42000 && GetRAX==0x1357) bits|=1;
  SetRAX(0x1357);
  if (1200==branch_rip_half && GetRAX==0x1357) bits|=2;
  SetRAX(0x1357);
  if (branch_rip_byte==0x80 && GetRAX==0x1357) bits|=4;
  return bits;
}

I64 BranchRipTest()
{
  I64 noreg bits=0;
  SetRAX(0x1357);
  if (branch_rip_byte && GetRAX==0x1357) bits|=1;
  SetRAX(0x1357);
  if (branch_rip_byte&0x80 && GetRAX==0x1357) bits|=2;
  SetRAX(0x1357);
  if (branch_rip_bits&(1<<17) && GetRAX==0x1357) bits|=4;
  return bits;
}

I64 BranchRipChain(I64 noreg x)
{
  if (-3<x<branch_rip_array[1]) return 1;
  return 0;
}

U0 IntegerBranchProbe()
{
  "CB %X %X %X\n",BranchSigned(-1,1),BranchUnsigned(-1,1),BranchEqual(-1,-1);
  "CB %X %X %X\n",BranchNegated(7),BranchNegated(-129),BranchNegated(-130);
  "CB %X %X %X\n",BranchBothCalls,BranchMutate(10),BranchPositive(5);
  "CB %X %X %X\n",BranchFlags(0,1),BranchFlags(0,0),BranchFlags(0x8000000000000000,1);
  "CB %X %X %X\n",BranchLeftImmediate(1),BranchLeftImmediate(-1),BranchWideImmediate(0x100000001);
  "CB %X %X %X\n",BranchNarrow(127),BranchNarrow(-128),BranchFlags(1,0x8000000000000000);
  "CB %X %X %X\n",BranchWord(32767),BranchWord(-32768),BranchDWord(-2147483648);
  "CB mask %X %X %X %X %X %X %X\n",BranchMaskByte(128),BranchMaskWord(32768),
      BranchMaskDWord(0x80000000),BranchMaskByte(256),BranchMaskRAX(0x1010000C0000000),
      BranchMaskQWord(0x8000000000000000),BranchMaskWideTest(0x80000000);
  "CB memory %X %X %X %X %X\n",BranchMixedMemory(0,-2147483648),
      BranchMixedMemory(7,7),BranchByteMemory(0x80),BranchByteMemory(0),BranchReturnFlags;
  "CB rip %X %X %X %X %X %X %X %X\n",BranchRipRight(1),BranchRipRight(42000),
      BranchRipLeft(1),BranchRipLeft(42000),BranchRipImmediate,BranchRipTest,
      BranchRipChain(41),BranchRipChain(42);
  "CB DONE\n";
}

IntegerBranchProbe;
