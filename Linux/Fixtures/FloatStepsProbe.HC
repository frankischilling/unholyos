// Companion to FloatBranchesProbe.HC. FBGet reads the integer bits of RAX.
// Terry A. Davis, TempleOS Compiler/BackFB.HC, ICFPreIncDec and ICFPostIncDec.
I64i FSFrame(F64 noreg *p)
{
  (*p)++;
  return FBGet;
}

I64i FSReg(F64 reg RSI *p)
{
  --(*p);
  return FBGet;
}

F64 FSOld(F64 reg RSI *p)
{
  return (*p)++;
}

I64i FSIndex(I64i *i)
{
  return (*i)++;
}

I64i FSDec(F64 reg RSI *p,I64i *i)
{
  p[FSIndex(i)]--;
  return FBGet;
}

I64i FSAdvance(F64 reg RSI *p)
{
  (*p++)++;
  return FBGet;
}

// IC_TO_I64 in Compiler/CompilerA.HH. An explicit call consumes RAX.
_intern 0x1B I64i FSTrunc(F64 a);

I64i FSImplicit(F64 noreg a)
{
  return a++;
}

I64i FSDecrement(F64 noreg *p)
{
  return (*p)--;
}

I64i FSIncrement(F64 reg RSI *p)
{
  return (*p)++;
}

I64i FSExplicit(F64 a)
{
  return FSTrunc(a++);
}

F64 FSProduct(F64 a)
{
  return a++*2.0;
}

F64 FSDifference(F64 a)
{
  return a-- - 1.0;
}

F64 FSExtra(F64 *p)
{
  return (*p)++-0x4340000000000000(F64);
}

public I64i _FloatSteps()
{
  F64 p[3],a;
  I64i i=1,res=0;
  p[0]=4.0;
  p[1]=8.0;
  p[2]=2.5;
  if (FSFrame(p)==0x4014000000000000 && p[0]==5.0) res|=1;
  if (FSReg(p)==0x4010000000000000 && p[0]==4.0) res|=2;
  if (FSOld(p)==4.0 && p[0]==5.0) res|=4;
  if (FSDec(p,&i)==0x401C000000000000 && p[1]==7.0 && i==2) res|=8;
  if (FSAdvance(p)==0x4018000000000000 && p[0]==6.0) res|=16;
  a=p[FSIndex(&i)]--;
  if (a==2.5 && p[2]==1.5 && i==3) res|=32;
  i=0;
  a=++p[FSIndex(&i)];
  if (a==7.0 && p[0]==7.0 && i==1) res|=64;
  if (p[1]==7.0 && p[2]==1.5) res|=128;
  if (FSImplicit(4.75)==5) res|=256;
  if (FSExplicit(4.75)==4) res|=512;
  if (FSDecrement(p)==6 && p[0]==6.0) res|=1024;
  if (FSIncrement(p+2)==2 && p[2]==2.5) res|=2048;
  // The stock lexer reads 4.75 as 0x4013000000000001. Use exact inputs
  // here so the arithmetic checks measure only the x87 operations.
  a=0x4013000000000000(F64);
  if (FSProduct(a)==0x4027000000000000(F64)) res|=4096;
  if (FSDifference(a)==0x4006000000000000(F64)) res|=8192;
  if (FSImplicit(-4.75)==-3 && FSExplicit(-4.75)==-4) res|=16384;
  if (FSOld(p)==6.0 && p[0]==7.0) res|=32768;
  // 2^53+1 rounds back to 2^53 in memory but remains exact in ST0.
  p[0]=0x4340000000000000(F64);
  if (FSExtra(p)==1.0 && p[0]==0x4340000000000000(F64)) res|=65536;
  return res;
}
