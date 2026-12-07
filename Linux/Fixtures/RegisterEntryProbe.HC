I64 ReadInheritedNamed()
{
  I64 reg RSI local;
  return local;
}

I64 CallInheritedNamed(I64 seed)
{
  I64 reg RSI marker=seed;
  return ReadInheritedNamed;
}

I64 ReadInheritedNarrow()
{
  U8 reg RSI local;
  return local;
}

I64 CallInheritedNarrow(I64 seed)
{
  I64 reg RSI marker=seed;
  return ReadInheritedNarrow;
}

I64 ReadInheritedAuto()
{
  I64 local;
  return local;
}

I64 CallInheritedAuto(I64 seed)
{
  I64 reg RSI marker=seed;
  return ReadInheritedAuto;
}

I64 ReadNarrowParameter(U8 reg RSI param)
{
  return param;
}

"RE named %d\n",CallInheritedNamed(0x1234);
"RE narrow %d\n",CallInheritedNarrow(0x187);
"RE auto %d\n",CallInheritedAuto(0x2345);
"RE param %d DONE\n",ReadNarrowParameter(0x167);
