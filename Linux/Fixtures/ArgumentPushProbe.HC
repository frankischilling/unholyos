I64 arg_push_seen;

I64 ArgPushRAX(I64 value)
{
  I64 held=GetRAX;
  arg_push_seen=value;
  return held;
}

I64 ArgPushFloatRAX(F64 value)
{
  I64 held=GetRAX;
  arg_push_seen=value(I64);
  return held;
}

I64 ArgPushMarker()
{
  return 0x78;
}

I64 ArgPushRegister(I64 reg R12 n)
{
  ArgPushMarker;
  return ArgPushRAX(n);
}

I64 ArgPushFrame(I64 noreg n)
{
  ArgPushMarker;
  return ArgPushRAX(n);
}

I64 ArgPushNarrow(I16 noreg n)
{
  ArgPushMarker;
  return ArgPushRAX(n);
}

I64 ArgPushIndexed(I64 reg R12 *values,I64 reg R13 i)
{
  ArgPushMarker;
  return ArgPushRAX(values[i]);
}

I64 ArgPushImmediate()
{
  ArgPushMarker;
  return ArgPushRAX(-128);
}

I64 ArgPushDword()
{
  ArgPushMarker;
  return ArgPushRAX(-0x80000000);
}

I64 ArgPushUnsigned()
{
  ArgPushMarker;
  return ArgPushRAX(0x80000000);
}

I64 ArgPushWide()
{
  ArgPushMarker;
  return ArgPushRAX(0x123456789);
}

I64 ArgPushFloat()
{
  ArgPushMarker;
  return ArgPushFloatRAX(1.5);
}

I64 held,values[2];
values[1]=0x8D;
held=ArgPushRegister(4);
"Arg reg %X %X\n",held,arg_push_seen;
held=ArgPushFrame(6);
"Arg frame %X %X\n",held,arg_push_seen;
held=ArgPushNarrow(-17);
"Arg narrow %X %X\n",held,arg_push_seen;
held=ArgPushIndexed(values,1);
"Arg index %X %X\n",held,arg_push_seen;
held=ArgPushImmediate;
"Arg small %X %X\n",held,arg_push_seen;
held=ArgPushDword;
"Arg dword %X %X\n",held,arg_push_seen;
held=ArgPushUnsigned;
"Arg unsigned %X %X\n",held,arg_push_seen;
held=ArgPushWide;
"Arg large %X %X\n",held,arg_push_seen;
held=ArgPushFloat;
"Arg float %X %X DONE\n",held,arg_push_seen;
