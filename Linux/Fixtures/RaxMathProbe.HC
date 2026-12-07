I64 rax_math_value;
I16 rax_math_narrow;
U64 rax_math_unsigned;

I64 RaxMathMul()
{
  rax_math_value=17;
  SetRAX(-3);
  rax_math_value*=GetRAX;
  return GetRAX;
}

I64 RaxMathDiv()
{
  static I64 value;
  value=-53;
  SetRAX(4);
  return value/=GetRAX;
}

I64 RaxMathMod()
{
  rax_math_value=-53;
  SetRAX(4);
  rax_math_value%=GetRAX;
  return GetRAX;
}

I64 RaxMathModUsed()
{
  rax_math_value=-53;
  SetRAX(4);
  return rax_math_value%=GetRAX;
}

I64 RaxMathShl()
{
  rax_math_value=17;
  SetRAX(3);
  rax_math_value<<=GetRAX;
  return GetRAX;
}

I64 RaxMathShr()
{
  rax_math_value=-64;
  SetRAX(3);
  return rax_math_value>>=GetRAX;
}

U64 RaxMathShrUnsigned()
{
  rax_math_unsigned=0x8000000000000000;
  SetRAX(3);
  return rax_math_unsigned>>=GetRAX;
}

U64 RaxMathDivUnsigned()
{
  rax_math_unsigned=0x8000000000000000;
  SetRAX(2);
  return rax_math_unsigned/=GetRAX;
}

I64 RaxMathNarrow()
{
  rax_math_narrow=20000;
  SetRAX(3);
  return rax_math_narrow*=GetRAX;
}

I64 rax_math_result;
rax_math_result=RaxMathMul;
"RM mul %d %d\n",rax_math_result,rax_math_value;
"RM div %d\n",RaxMathDiv;
rax_math_result=RaxMathMod;
"RM mod %d %d\n",rax_math_result,rax_math_value;
rax_math_result=RaxMathModUsed;
"RM rem %d %d\n",rax_math_result,rax_math_value;
rax_math_result=RaxMathShl;
"RM shl %d %d\n",rax_math_result,rax_math_value;
"RM sar %d\n",RaxMathShr;
"RM shr %X\n",RaxMathShrUnsigned;
"RM udiv %X\n",RaxMathDivUnsigned;
rax_math_result=RaxMathNarrow;
"RM narrow %d %d DONE\n",rax_math_result,rax_math_narrow;
