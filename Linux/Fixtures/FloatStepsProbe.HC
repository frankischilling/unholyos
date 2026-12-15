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
  return res;
}
