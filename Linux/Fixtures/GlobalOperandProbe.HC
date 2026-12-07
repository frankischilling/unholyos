I64 arg_global_seen,arg_global_word=0x4D;
I16 arg_global_small=-19;
U32 arg_global_unsigned=0xF1234567;
F64 arg_global_float=1.5;
I64 arg_global_array[2]={0x15,0x9B};

I64 ArgGlobalRAX(I64 value)
{
  I64 held=GetRAX;
  arg_global_seen=value;
  return held;
}

I64 ArgGlobalFloatRAX(F64 value)
{
  I64 held=GetRAX;
  arg_global_seen=value(I64);
  return held;
}

I64 ArgGlobalMarker()
{
  return 0x78;
}

I64 ArgGlobalWord()
{
  ArgGlobalMarker;
  return ArgGlobalRAX(arg_global_word);
}

I64 ArgGlobalSmall()
{
  ArgGlobalMarker;
  return ArgGlobalRAX(arg_global_small);
}

I64 ArgGlobalUnsigned()
{
  ArgGlobalMarker;
  return ArgGlobalRAX(arg_global_unsigned);
}

I64 ArgGlobalFloat()
{
  ArgGlobalMarker;
  return ArgGlobalFloatRAX(arg_global_float);
}

I64 ArgGlobalZero()
{
  ArgGlobalMarker;
  return ArgGlobalRAX(arg_global_array[0]);
}

I64 ArgGlobalElement()
{
  ArgGlobalMarker;
  return ArgGlobalRAX(arg_global_array[1]);
}

I64 ArgGlobalStatic()
{
  static I64 value=0x83;
  ArgGlobalMarker;
  return ArgGlobalRAX(value);
}

I64 ArgGlobalAddress()
{
  ArgGlobalMarker;
  return ArgGlobalRAX(&arg_global_word);
}

I64 arg_result;
arg_result=ArgGlobalWord;
"GB word %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalSmall;
"GB small %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalUnsigned;
"GB unsigned %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalFloat;
"GB float %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalZero;
"GB zero %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalElement;
"GB element %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalStatic;
"GB static %d %X\n",arg_result==0x78,arg_global_seen;
arg_result=ArgGlobalAddress;
"GB address %d %d DONE\n",(arg_result==0x78)+2*(arg_result==&arg_global_word),
      arg_global_seen==&arg_global_word;
