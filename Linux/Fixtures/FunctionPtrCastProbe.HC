I64 FunCastPair(I64 x,I64 y)
{
  return x*10+y;
}

F64 FunCastFloat(F64 x,I64 y)
{
  return x+y;
}

I64 FunCastArgs(I64 x,...)
{
  return x*100+argc*10+argv[0];
}

U8 *FunCastResult(U8 *text)
{
  return text+1;
}

U0 FunctionPtrCastProbe()
{
  I64 addr=&FunCastPair,indirect=&addr,table[2],ptr,result=0;
  I64 (*pair)(I64 x,I64 y=5);
  I64 (**slot)(I64,I64);
  F64 (*float_call)(F64,I64);
  I64 (*varargs_call)(I64,...);
  U8 *(*result_call)(U8 *);
  F64 cast_float,direct_float;
  U8 *text;
  pair=addr(I64 (*)(I64 x,I64 y=5));
  if (pair(3)==35)
    result|=1;
  pair=(addr)(I64 (*)(I64,I64));
  if (pair(2,7)==27)
    result|=2;
  slot=indirect(I64 (**)(I64,I64));
  if ((*slot)(4,1)==41)
    result|=4;
  addr=&FunCastFloat;
  float_call=addr(F64 (*)(F64,I64));
  cast_float=float_call(1.75,6.25);
  direct_float=FunCastFloat(1.75,6.25);
  if (cast_float(U64)==0x401F000000000000 &&
      direct_float(U64)==0x401F000000000000)
    result|=8;
  else
    "Function pointer float %016X direct %016X\n",cast_float(U64),direct_float(U64);
  addr=&FunCastArgs;
  varargs_call=addr(I64 (*)(I64,...));
  if (varargs_call(3,6,9)==326)
    result|=16;
  addr=&FunCastResult;
  result_call=addr(U8 *(*)(U8 *));
  text=result_call("AZ");
  if (*text=='Z')
    result|=32;
  table[0]=&FunCastArgs;
  table[1]=&FunCastPair;
  ptr=&table[0];
  pair=(ptr)(I64 (*)(I64,I64)[2])[1];
  if (pair(4,3)==43)
    result|=64;
  "Function pointer casts %02X DONE\n",result;
}

FunctionPtrCastProbe;
