// Compiler/CompilerA.HH and Kernel/KernelB.HH, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c. Cmp starts with internal types.
_intern 0x6F I64i RAGet();
_intern 0x70 U0i RASet(I64i d);

I64i RAArg(I64i noreg a)
{
  return a;
}

I64i RAPair(I64i reg R11 sum,I64i reg RSI n)
{
  sum+=RAArg(n)+RAArg(3);
  sum-=RAArg(n)&RAArg(7);
  sum^=RAArg(n)|RAArg(32);
  sum|=RAArg(n)^RAArg(63);
  return sum;
}

I64i RAAlias(I64i reg R14 a,I64i reg R15 b)
{
  b=a+b;
  a=b-a;
  b=a^b;
  a=b|a;
  b=a&b;
  b=b+b;
  return b;
}

I64i RAStore(U8i reg RDI *dst,I64i reg RSI a,I64i reg R12 i)
{
  dst[1]=a&0xFFFF;
  dst(U16i *)[i]=a^0x0102;
  dst(U32i *)[1]=a+0x100000000;
  return RAGet;
}

I64i RAImmediate(I64i reg R14 a)
{
  RASet(91);
  a+=1;
  a-=1;
  a^=127;
  a|=256;
  a&=511;
  return RAGet;
}

I64i RAShift(I64i reg RSI a,U64i reg RDI b)
{
  I64i reg R10 x;
  U64i reg R11 y;
  x=a>>3;
  y=b>>2;
  x=x<<1;
  return x+y;
}

I64i RAUsed(I64i reg R11 sum,I64i reg R10 a)
{
  I64i value=(sum+=RAArg(a)+RAArg(a));
  return sum*100+value;
}

I64i RABits(I64i reg R15 value,I64i mode)
{
  switch (mode) {
    case 0: value&=~4; break;
    case 1: value^=2; break;
    case 2: value|=128; break;
    case 3: value|=64; break;
    case 4: value^=0x100000000; break;
    case 5: value&=~0x100000000; break;
  }
  return value;
}

I64i RAOffsets(U8i reg RDI *p,I64i reg RSI a)
{
  RASet(97);
  p[0]=a+1;
  p[1]=a-1;
  p(U16i *)[1]=a+256;
  p(U32i *)[1]=a-127;
  return RAGet;
}

public I64i _RegisterArithmetic()
{
  I64i res=0,n=-1;
  if (RAPair(10,13)==((10+16-5)^45|50))
    res|=1;
  if (RAAlias(17,5)==((22^5)<<1))
    res|=2;
  if (RAStore(&n,0x1234,1)==0x1336)
    res|=4;
  if (n==0x1234133634FF)
    res|=8;
  if (RAImmediate(17)==91)
    res|=16;
  if (RAShift(-64,0x8000000000000000)==0x1FFFFFFFFFFFFFF0)
    res|=32;
  if (RAUsed(5,7)==1919)
    res|=64;
  if (RAPair(17,0x100000007)==((17+0x10000000A-7)^0x100000027|0x100000038))
    res|=128;
  if (RABits(0x10000000F,0)==11 && RABits(0x100000007,1)==5)
    res|=256;
  if (RABits(0x100000000,2)==128 && RABits(0x100000000,3)==0x100000040)
    res|=512;
  if (RABits(0x200000000,4)==0x300000000 && RABits(0x300000005,5)==0x200000005)
    res|=1024;
  if (RAOffsets(&n,0xFF)==0x100 && n==0x8001FFFE00)
    res|=2048;
  return res;
}
