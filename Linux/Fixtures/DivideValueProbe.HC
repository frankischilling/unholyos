I64 DVMark(I64 noreg x)
{
  return x;
}

I64 DVClobber(I64 noreg x,I64 noreg y)
{
  asm { MOV R9,U64 &y[RBP] }
  return x;
}

I64 DVQuo(I64 noreg a,I64 noreg b)
{
  return a/b;
}

I64 DVRem(I64 noreg a,I64 noreg b)
{
  return a%b;
}

I64 DVUQuo(U64 noreg a,U64 noreg b)
{
  return a/b;
}

I64 DVURem(U64 noreg a,U64 noreg b)
{
  return a%b;
}

I64 DVShr(I64 noreg a,I64 noreg b)
{
  return a>>b;
}

I64 DVShl(I64 noreg a,I64 noreg b)
{
  return a<<b;
}

I64 DVUShr(U64 noreg a,U64 noreg b)
{
  return a>>b;
}

I64 DVL(I64 noreg a,I64 noreg b)
{
  return DVMark(a)/b;
}

I64 DVR(I64 noreg a,I64 noreg b)
{
  return a%DVMark(b);
}

I64 DVOuter(I64 noreg a,I64 noreg b)
{
  return DVMark(32)+DVClobber(a,7)/b;
}

I64 DVOuterRem(I64 noreg a,I64 noreg b)
{
  return DVMark(32)+DVClobber(a,7)%b;
}

I64 DVImm(I64 noreg a)
{
  return a/7;
}

I64 DVNegative(I64 noreg a)
{
  return a%-3;
}

I64 DVIndirect(I64 noreg a,I64 noreg b)
{
  I64 noreg (*fn)(I64 x,I64 y);
  fn=&DVClobber;
  return DVMark(32)+(*fn)(a,7)/b;
}

I64 DVDeep(I64 noreg a,I64 noreg b)
{
  return DVMark(32)+DVMark(a)/DVClobber(b,7);
}

I64 DVShift(I64 noreg a,I64 noreg b)
{
  return DVMark(32)+(DVMark(a)>>DVClobber(b,7));
}

U0 DVTest()
{
  I64 n=0;
  if (DVQuo(-23,7)==-3 && DVRem(-23,7)==-2) n|=1;
  if (DVUQuo(-1,3)==0x5555555555555555 && DVURem(-2,3)==2) n|=2;
  if (DVShr(-32,67)==-4 && DVShl(9,65)==18 && DVUShr(-1,60)==15) n|=4;
  if (DVL(33,7)==4 && DVR(33,7)==5) n|=8;
  if (DVOuter(10,3)==10 && DVOuterRem(10,3)==8) n|=16;
  if (DVImm(-13)==-1 && DVNegative(16)==1) n|=32;
  if (DVIndirect(10,3)==35) n|=64;
  if (DVDeep(10,3)==10 && DVShift(16,2)==11) n|=128;
  "Divide values %X DONE\n",n;
}

DVTest;
