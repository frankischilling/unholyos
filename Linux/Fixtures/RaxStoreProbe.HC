I64 rax_store_global;
I64 rax_store_array[2];
I16 rax_store_word;
U32 rax_store_unsigned;
F64 rax_store_float;

I64 RaxStoreGlobal()
{
  SetRAX(0x78);
  rax_store_global=GetRAX;
  return GetRAX;
}

I64 RaxStoreStatic()
{
  static I64 value;
  SetRAX(0x7A);
  value=GetRAX;
  return value;
}

I64 RaxStoreFrame()
{
  I64 noreg value;
  SetRAX(0x7C);
  value=GetRAX;
  return value;
}

I64 RaxStorePointer(I64 noreg *p,I64 noreg i)
{
  SetRAX(0x7E);
  p[i]=GetRAX;
  return p[i];
}

I64 RaxStoreArray()
{
  SetRAX(0x81);
  rax_store_array[1]=GetRAX;
  return rax_store_array[1];
}

I64 RaxStoreNarrow()
{
  SetRAX(0x1234FFED);
  rax_store_word=GetRAX;
  return GetRAX;
}

I64 RaxStoreUsed()
{
  SetRAX(0x12345678F1234567);
  return rax_store_unsigned=GetRAX;
}

I64 RaxStoreFloat()
{
  SetRAX(7);
  rax_store_float=GetRAX;
  return GetRAX;
}

I64 rax_store_result;
rax_store_result=RaxStoreGlobal;
"RW global %d %d\n",rax_store_result==0x78,rax_store_global==0x78;
"RW static %d 0\n",RaxStoreStatic==0x7A;
"RW frame %d 0\n",RaxStoreFrame==0x7C;
"RW pointer %d 0\n",RaxStorePointer(rax_store_array,0)==0x7E;
"RW array %d 0\n",RaxStoreArray==0x81;
rax_store_result=RaxStoreNarrow;
"RW narrow %d %d\n",rax_store_result==0x1234FFED,rax_store_word==-19;
rax_store_result=RaxStoreUsed;
"RW used %d %d\n",rax_store_result==0xF1234567,rax_store_unsigned==0xF1234567;
rax_store_result=RaxStoreFloat;
"RW float %d %d DONE\n",rax_store_result==0x401C000000000000,rax_store_float==7.0;
