// OptPass3.HC converts literals before BackLib.HC pushes the arguments.
I64 al_seen;

I64 ALFloat(F64 noreg value)
{
  I64 held=GetRAX;
  al_seen=value(I64);
  return held;
}

I64 ALInt(I64 noreg value)
{
  I64 held=GetRAX;
  al_seen=value;
  return held;
}

U0 ALCheck()
{
  I64 mask=0,r;
  SetRAX(37);
  r=ALFloat(0);
  if (r==37 && !al_seen) mask|=1;
  SetRAX(39);
  r=ALFloat(-3);
  if (r==39 && al_seen==0xC008000000000000) mask|=2;
  SetRAX(41);
  r=ALFloat(0x20000000000001);
  if (r==41 && al_seen==0x4340000000000000) mask|=4;
  SetRAX(43);
  r=ALInt(-4.875);
  if (r==43 && al_seen==-4) mask|=8;
  SetRAX(45);
  r=ALInt(2147483648.625);
  if (r==45 && al_seen==0x80000000) mask|=16;
  SetRAX(47);
  r=ALInt(0.125);
  if (r==47 && !al_seen) mask|=32;
  "Literal push %X DONE\n",mask;
}

ALCheck;
