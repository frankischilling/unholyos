I64 arg_value_seen,arg_value_scratch;

I64 ArgValueMarker()
{
  return 0x78;
}

I64 ArgValueReadString(U8 *str)
{
  I64 held=GetRAX;
  arg_value_seen=*str;
  return held;
}

I64 ArgValueReadFloat(F64 noreg value)
{
  I64 noreg held,noreg scratch;
  asm {
    MOV I64 &held[RBP],RAX
    MOV I64 &scratch[RBP],RBX
  }
  arg_value_scratch=scratch;
  arg_value_seen=value(I64);
  return held;
}

I64 ArgValueString()
{
  ArgValueMarker;
  return ArgValueReadString("X");
}

I64 ArgValueFloat(F64 noreg x,F64 noreg y)
{
  ArgValueMarker;
  return ArgValueReadFloat(x+y);
}

I64 held;
held=ArgValueString;
"Arg literal %d %X\n",held==0x78,arg_value_seen;
held=ArgValueFloat(1.5,2.0);
"Arg x87 %X %X %X DONE\n",held,arg_value_seen,arg_value_scratch;
