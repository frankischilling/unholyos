I64 RaxFrameAdd()
{
  I64 noreg x=17;
  SetRAX(3);
  x+=GetRAX;
  return GetRAX;
}

I64 RaxFrameMod()
{
  I64 noreg x=-53;
  SetRAX(4);
  x%=GetRAX;
  return GetRAX;
}

I64 RaxFrameMul()
{
  I16 noreg x=20000;
  SetRAX(3);
  return x*=GetRAX;
}

I64 RaxFrameReg()
{
  I64 reg x=17;
  SetRAX(3);
  x+=GetRAX;
  return GetRAX;
}

I64 RaxFrameArray()
{
  I64 values[2];
  I64 noreg incoming;
  values[1]=0x7FFF;
  SetRAX(3);
  values[1]^=GetRAX;
  incoming=GetRAX;
  return incoming==3 && values[1]==0x7FFC;
}

I64 RaxFrameShift()
{
  I16 noreg x=0x7FFF;
  I64 noreg shifted;
  SetRAX(3);
  shifted=x<<=GetRAX;
  if (x!=-8)
    return -1;
  return shifted;
}

"RF add %d\n",RaxFrameAdd;
"RF mod %d\n",RaxFrameMod;
"RF mul %d\n",RaxFrameMul;
"RF reg %d\n",RaxFrameReg;
"RF array %d\n",RaxFrameArray;
"RF shl %d DONE\n",RaxFrameShift;
