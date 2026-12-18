// BackA.HC negates the literal before picking ADD, INC or DEC.
// Read CF immediately after the result reaches RAX.
I64 DeltaSubThree(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-3);
  return GetRFlags&1;
}

I64 DeltaDec(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-1);
  return GetRFlags&1;
}

I64 DeltaInc(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x+1);
  return GetRFlags&1;
}

I64 DeltaZero(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x+0);
  return GetRFlags&1;
}

I64 DeltaSub128(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-128);
  return GetRFlags&1;
}

I64 DeltaSub129(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-129);
  return GetRFlags&1;
}

I64 DeltaSubPos32(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-0x80000000);
  return GetRFlags&1;
}

I64 DeltaSubNeg32(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-(-0x80000000));
  return GetRFlags&1;
}

I64 DeltaSubWide(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x-0x100000000);
  return GetRFlags&1;
}

I64 DeltaAddWide(I64 noreg x)
{
  SetRFlags(GetRFlags|1);
  SetRAX(x+0x100000000);
  return GetRFlags&1;
}

I64 DeltaClear(I64 noreg x)
{
  SetRFlags(GetRFlags&~1);
  SetRAX(x-1);
  return GetRFlags&1;
}

U0 DeltaTest()
{
  I64 bits=0;
  if (!DeltaSubThree(0) && DeltaSubThree(8) && DeltaSubThree(-1)) bits|=1;
  if (DeltaDec(0) && DeltaDec(8) && DeltaDec(-1)) bits|=2;
  if (DeltaInc(0) && DeltaInc(8) && DeltaInc(-1)) bits|=4;
  if (DeltaZero(0) && DeltaZero(8) && DeltaZero(-1)) bits|=8;
  if (!DeltaSub128(0) && !DeltaSub128(8) && DeltaSub128(-1)) bits|=16;
  if (!DeltaSub129(0) && !DeltaSub129(8) && DeltaSub129(-1)) bits|=32;
  if (!DeltaSubPos32(0) && !DeltaSubPos32(8) && DeltaSubPos32(-1)) bits|=64;
  if (!DeltaSubNeg32(0) && !DeltaSubNeg32(8) && DeltaSubNeg32(-1)) bits|=128;
  if (!DeltaSubWide(0) && !DeltaSubWide(8) && DeltaSubWide(-1)) bits|=256;
  if (!DeltaAddWide(0) && !DeltaAddWide(8) && DeltaAddWide(-1)) bits|=512;
  if (!DeltaClear(0) && !DeltaClear(1)) bits|=1024;
  "Delta flags %X DONE\n",bits;
}
DeltaTest;
