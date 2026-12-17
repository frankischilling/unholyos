// Terry A. Davis's Compiler/OptPass6.HC and Compiler/BackFA.HC.
// A direct call may change a live R9 value. An indirect call saves it.
F64 IFMark(F64 noreg x)
{
  return x;
}

F64 IFClobber(F64 noreg y)
{
  asm { MOV R9,0x4000000000000000 }
  return y;
}

F64 IFBoth(F64 noreg x,F64 noreg y)
{
  return IFMark(x)+IFClobber(y);
}

F64 IFTempL(F64 noreg x,F64 noreg y)
{
  return Sqr(x)-IFClobber(y);
}

F64 IFTempR(F64 noreg x,F64 noreg y)
{
  return IFMark(x)/Sqr(IFClobber(y));
}

F64 IFMixed(F64 noreg x,F64 noreg y)
{
  return Sqr(x)+(y*0.5);
}

F64 IFTimes(F64 noreg x,F64 noreg y)
{
  return x*y+IFClobber(y)*x;
}

F64 IFDiff(F64 noreg x,F64 noreg y)
{
  return x*y+(x-y);
}

F64 IFDirect(F64 noreg x,F64 noreg y)
{
  return Sqr(x)+Abs(IFClobber(y));
}

F64 IFIndirect(F64 noreg x,F64 noreg y)
{
  F64 noreg (*fn)(F64 z);
  fn=&IFClobber;
  return Sqr(x)+Abs((*fn)(y));
}

F64 IFGrouped(F64 noreg x,F64 noreg y)
{
  return (x+y)*(x-y);
}

F64 IFNest(F64 noreg x,F64 noreg y)
{
  return Sqr(x)+(Sqr(y)+Abs(IFClobber(x)));
}

F64 IFThree(F64 noreg x,F64 noreg y)
{
  return Sqr(x)+Sqr(y)+Sqr(x);
}

F64 IFIn(F64 noreg x,F64 noreg y)
{
  return Sqr(Sqr(x)+Sqr(y));
}

F64 IFOuter(F64 noreg x,F64 noreg y)
{
  return Sqr(x)+IFDirect(x,y);
}

F64 IFRatio(F64 noreg x,F64 noreg y)
{
  return Sqr(x)/(Abs(y)+1.0);
}

F64 IFChange(F64 noreg *p)
{
  *p=11.0;
  return 4.0;
}

F64 IFLate(F64 noreg x)
{
  return x-IFChange(&x);
}

F64 IFR8(F64 noreg x,F64 noreg y)
{
  return IFClobber(y)*x;
}

F64 IFRegSub(F64 reg RSI x,F64 noreg y)
{
  return IFClobber(y)-x;
}

F64 IFShort(F64 noreg x)
{
  return IFClobber(x)-1.25;
}

U0 FloatStackProbe()
{
  I64 n=0;
  I64 reg RDI r;
  F64 reg RSI value;
  if (IFBoth(3,4)==6.0) n|=1;
  if (IFTempL(3,4)==-2.0) n|=2;
  if (IFTempR(3,4)==0.125) n|=4;
  if (IFMixed(3,4)==11.0) n|=8;
  if (IFTimes(3,4)==14.0) n|=16;
  if (IFDiff(3,4)==11.0) n|=32;
  if (IFDirect(3,4)==6.0) n|=64;
  if (IFIndirect(3,4)==13.0) n|=128;
  if (IFGrouped(3,4)==-7.0) n|=256;
  if (IFNest(3,4)==21.0) n|=512;
  if (IFThree(3,4)==34.0) n|=1024;
  if (IFIn(3,4)==625.0) n|=2048;
  if (IFOuter(3,4)==15.0) n|=4096;
  if (IFRatio(6,3)==9.0) n|=8192;
  if (IFLate(3)==7.0) n|=16384;
  asm { MOV R8,42 }
  value=IFR8(3,4);
  asm { MOV RDI,R8 }
  if (value==12.0 && r==0x4010000000000000) n|=32768;
  if (IFRegSub(3,4)==1.0 && IFShort(4)(I64)==0x4006000000000000) n|=65536;
  "Float slots %X DONE\n",n;
}

FloatStackProbe;
