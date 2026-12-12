// Compiler/CompilerA.HH and Kernel/KernelB.HH, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c. Use the internal GetRAX and SetRAX.
_intern 0x6F I64i FBGet();
_intern 0x70 U0i FBSet(I64i n);

I64i FBOrder(F64 a,F64 b)
{
  I64i res=0;
  if (a<b) res|=1;
  if (a<=b) res|=2;
  if (a>b) res|=4;
  if (a>=b) res|=8;
  return res;
}

I64i FBCmp(F64 a,F64 b)
{
  FBSet(37);
  if (a<b) return FBGet;
  return 0;
}

I64i FBCopy(F64 reg RSI *p,F64 a)
{
  FBSet(91);
  p[1]=a;
  return FBGet;
}

I64i FBStep(F64 a)
{
  a++;
  return FBGet;
}

I64i FBDigits(I64i a,I64i b)
{
  return a*100+b;
}

I64i FBConvert(F64 a,F64 b)
{
  return FBDigits(a,b);
}

I64i FBLimit(F64 x)
{
  FBSet(77);
  if (x<=1.0) return FBGet;
  if (2.5<x) return FBGet;
  return 0;
}

I64i FBInteger(F64 x)
{
  FBSet(23);
  if (x<3) return FBGet;
  return 0;
}

I64i FBLiteral(F64 reg RSI *p)
{
  FBSet(43);
  p[0]=0.0;
  p[1]=3.5;
  return FBGet;
}

F64 fb_limit;

I64i FBSlots(F64 reg RSI *p,I64i reg R10 i)
{
  F64 a,b;
  a=p[i]++;
  b=--p[i+1];
  fb_limit=a;
  fb_limit++;
  if (fb_limit>p[i+1] && p[i]>=fb_limit)
    return FBDigits(a,b);
  return 0;
}

public I64i _FloatBranches()
{
  I64i res=0;
  F64 z=0.0,m=0x8000000000000000(F64),q=0x7FF8000000000023(F64);
  F64 p[4],a=2.5,b;
  if (FBOrder(1.0,2.0)==3) res|=1;
  if (FBOrder(2.0,1.0)==12) res|=2;
  if (FBOrder(z,m)==10 && FBOrder(m,z)==10) res|=4;
  if (FBOrder(q,1.0)==12 && FBOrder(1.0,q)==12) res|=8;
  if (FBCmp(-1.0,z)==37) res|=16;
  if (FBCopy(p,m)==91 && p[1]==m) res|=32;
  if (FBStep(a)==0x400C000000000000) res|=64;
  if (FBConvert(12.875,-3.75)==1197) res|=128;
  p[1]=3.5;
  p[2]=2.5;
  if (FBSlots(p,1)==301 && p[1]==4.5 && p[2]==1.5) res|=256;
  b=++a;
  if (b==3.5 && a==3.5) res|=512;
  b=a--;
  if (b==3.5 && a==2.5) res|=1024;
  if (FBOrder(0xFFF0000000000000(F64),0x7FF0000000000000(F64))==3)
    res|=2048;
  if (FBLimit(1.0)==77 && FBLimit(1.5)==0) res|=4096;
  if (FBLimit(2.5)==0 && FBLimit(3.0)==77) res|=8192;
  if (FBInteger(2.5)==23 && FBInteger(3.0)==0) res|=16384;
  if (FBLiteral(p)==43 && p[0]==0.0 && p[1]==3.5) res|=32768;
  return res;
}
