Bool NarrowRegU8()
{
  U8 a=255,noreg b=255;
  a=a+2;
  b=b+2;
  return a==0x101 && b==1;
}

Bool NarrowRegI8()
{
  I8 a=127,noreg b=127;
  a=a+2;
  b=b+2;
  return a==129 && b==-127;
}

Bool NarrowRegU16()
{
  U16 a=65535,noreg b=65535;
  a=a+2;
  b=b+2;
  return a==0x10001 && b==1;
}

Bool NarrowRegI16()
{
  I16 a=32767,noreg b=32767;
  a=a+2;
  b=b+2;
  return a==32769 && b==-32767;
}

Bool NarrowRegU32()
{
  U32 a=0xFFFFFFFF,noreg b=0xFFFFFFFF;
  a=a+2;
  b=b+2;
  return a==0x100000001 && b==1;
}

Bool NarrowRegI32()
{
  I32 a=0x7FFFFFFF,noreg b=0x7FFFFFFF;
  a=a+2;
  b=b+2;
  return a==2147483649 && b==-2147483647;
}

I64 NarrowRegLeaf(I64 number)
{
  return number+1;
}

Bool NarrowRegAcrossCall()
{
  U32 held=0xFFFFFFFF;
  held=held+2;
  I64 length=NarrowRegLeaf(2);
  return held+length==0x100000004;
}

I64 NarrowRegArgument(U32 reg value)
{
  value=value+0x100000000;
  I64 length=NarrowRegLeaf(2);
  return value+length;
}

U0 NarrowRegisterProbe()
{
  I64 result=0;
  if (NarrowRegU8) result|=1;
  if (NarrowRegI8) result|=2;
  if (NarrowRegU16) result|=4;
  if (NarrowRegI16) result|=8;
  if (NarrowRegU32) result|=16;
  if (NarrowRegI32) result|=32;
  if (NarrowRegAcrossCall) result|=64;
  if (NarrowRegArgument(5)==8 && NarrowRegArgument(0x100000005)==8) result|=128;
  "Narrow registers %02X\n",result;
}
NarrowRegisterProbe;
