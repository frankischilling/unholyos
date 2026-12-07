I64 RaxLocalAuto()
{
  I64 x=17;
  SetRAX(3);
  x<<=GetRAX;
  return GetRAX;
}

I64 RaxLocalReg()
{
  I64 reg x=17;
  SetRAX(3);
  x<<=GetRAX;
  return GetRAX;
}

I64 RaxLocalFrame()
{
  I64 noreg x=17;
  SetRAX(3);
  x<<=GetRAX;
  return GetRAX;
}

I64 RaxLocalRight()
{
  I64 reg x=-64;
  SetRAX(3);
  x>>=GetRAX;
  return GetRAX;
}

I64 RaxLocalSigned()
{
  I16 reg x=0x7FFF;
  SetRAX(3);
  x+=GetRAX;
  return x;
}

I64 RaxLocalUnsigned()
{
  U16 reg x=0xFFFF;
  SetRAX(3);
  x+=GetRAX;
  return x;
}

I64 RaxLocalArgument(I16 reg x)
{
  SetRAX(3);
  x+=GetRAX;
  return x;
}

I64 RaxLocalPlain()
{
  I16 reg x=0;
  SetRAX(0x8002);
  x=GetRAX;
  return x;
}

I64 RaxLocalUsed()
{
  I16 reg x=0x7FFF;
  SetRAX(3);
  return x<<=GetRAX;
}

I64 RaxLocalMul()
{
  I64 reg x=17;
  SetRAX(-3);
  x*=GetRAX;
  I64 noreg product=GetRAX;
  if (product==x)
    return x;
  return 0;
}

I64 RaxLocalMod()
{
  I64 reg x=-53;
  SetRAX(4);
  x%=GetRAX;
  I64 noreg quotient=GetRAX;
  if (x==-1)
    return quotient;
  return 0;
}

I64 NarrowLocalLargeAdd(U32 reg value)
{
  value=value+0x180000001;
  return value;
}

I64 NarrowLocalLargeSub(U32 reg value)
{
  value=value-0x180000001;
  return value;
}

"RL auto %d\n",RaxLocalAuto;
"RL reg %d\n",RaxLocalReg;
"RL frame %d\n",RaxLocalFrame;
"RL right %d\n",RaxLocalRight;
"RL signed %d\n",RaxLocalSigned;
"RL unsigned %d\n",RaxLocalUnsigned;
"RL param %d\n",RaxLocalArgument(0x7FFF);
"RL plain %d\n",RaxLocalPlain;
"RL used %d\n",RaxLocalUsed;
"RL mul %d\n",RaxLocalMul;
"RL mod %d\n",RaxLocalMod;
"RL largeadd %d\n",NarrowLocalLargeAdd(5);
"RL largesub %d DONE\n",NarrowLocalLargeSub(5);
