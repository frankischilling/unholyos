I64i FEValue(F64 a,F64 b)
{
  return (a==b)+2*(a!=b);
}

I64i FEBranch(F64 a,F64 b)
{
  if (a==b) return 1;
  if (a!=b) return 2;
  return 0;
}

I64i FEMixed(I64i a,F64 b)
{
  return (a==b)+2*(a!=b);
}

I64i FEProduced(F64 a,F64 b)
{
  return (a*2.0==b)+2*(a*2.0!=b);
}

public I64i FEProbe()
{
  F64 z=0.0,m=0x8000000000000000(F64),q=0x7FF8000000000023(F64),
      r=0x7FF8000000000024(F64);
  I64i res=0;
  if (FEValue(z,m)==2 && FEValue(m,z)==2) res|=1;
  if (FEValue(q,q)==1) res|=2;
  if (FEValue(q,r)==2) res|=4;
  if (FEBranch(z,m)==2 && FEBranch(m,z)==2) res|=8;
  if (FEBranch(q,q)==1) res|=16;
  if (FEBranch(q,r)==2) res|=32;
  if (FEMixed(0,m)==2 && FEMixed(3,3.0)==1) res|=64;
  if (FEValue(3.0,3.0)==1 && FEValue(-3.0,3.0)==2) res|=128;
  if (FEProduced(-0.0,z)==2 && FEProduced(1.5,3.0)==1) res|=256;
  if (FEProduced(q,q)==1 && FEProduced(q,r)==2) res|=512;
  return res;
}
