I64 CMMark(I64 noreg x)
{
  return x;
}

I64 CMClobber(I64 noreg x,I64 noreg y)
{
  asm { MOV R9,U64 &y[RBP] }
  return x;
}

I64 CMEq(I64 noreg a,I64 noreg b)
{
  return CMMark(a)==CMClobber(b,1);
}

I64 CMNe(I64 noreg a,I64 noreg b)
{
  return CMMark(a)!=CMClobber(b,1);
}

I64 CMLt(I64 noreg a,I64 noreg b)
{
  return CMMark(a)<CMClobber(b,1);
}

I64 CMGt(I64 noreg a,I64 noreg b)
{
  return CMMark(a)>CMClobber(b,1);
}

I64 CMLte(I64 noreg a,I64 noreg b)
{
  return CMMark(a)<=CMClobber(b,1);
}

I64 CMGte(I64 noreg a,I64 noreg b)
{
  return CMMark(a)>=CMClobber(b,1);
}

I64 CMR(I64 reg a,I64 reg b)
{
  return a<=b;
}

I64 CMU(U64 noreg a,U64 noreg b)
{
  return a<b;
}

I64 CMI(I64 noreg a)
{
  return a==42;
}

I64 CMN(I8 noreg a)
{
  return a>=-7;
}

I64 CMLeft(I64 noreg a,I64 noreg b)
{
  return CMMark(a)<b;
}

I64 CMRight(I64 noreg a,I64 noreg b)
{
  return a>CMMark(b);
}

I64 CMLate(I64 noreg a,I64 noreg b)
{
  return a==(a=b);
}

I64 CMOuter(I64 noreg a,I64 noreg b)
{
  return CMMark(32)+(CMMark(a)<CMClobber(b,1));
}

I64 CMEqualFlags(I64 noreg a,I64 noreg b)
{
  I64 noreg value=a==b;
  I64 noreg flags=GetRFlags;
  return value<<16|(flags&0x8C5);
}

I64 CMLessFlags(I64 noreg a)
{
  I64 noreg value=a<42;
  I64 noreg flags=GetRFlags;
  return value<<16|(flags&0x8C5);
}

I64 CMScratch(I64 noreg a,I64 noreg b)
{
  I64 noreg value=a>=b;
  I64 noreg lo;
  I64 noreg hi;
  asm {
    MOV U64 &lo[RBP],RDX
    MOV U64 &hi[RBP],RCX
  }
  return value && lo==a && hi==b;
}

U0 CMTest()
{
  I64 n=0;
  if (CMEq(0,1) && !CMNe(0,1)) n|=1;
  if (CMLt(5,2) && CMGt(0,-1) && CMLte(2,1) && CMGte(0,1)) n|=2;
  if (CMR(-1,0) && !CMR(1,0) && CMU(1,-1) && !CMU(-1,1)) n|=4;
  if (CMI(42) && !CMI(41) && CMN(-7) && !CMN(-8)) n|=8;
  if (CMLeft(5,6) && CMRight(6,5) && CMLate(0,1)) n|=16;
  if (CMOuter(1,2)==2 && CMOuter(3,2)==1) n|=32;
  if (CMEqualFlags(4,4)==0x10000 && CMEqualFlags(4,5)==0x85) n|=64;
  if (CMLessFlags(41)==0x10001 && CMLessFlags(42)==0x44) n|=128;
  if (CMScratch(17,13)) n|=256;
  "Compare values %X DONE\n",n;
}

CMTest;
