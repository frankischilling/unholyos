I64 rax_update_value;
I16 rax_update_small;
I64 rax_update_array[2];

I64 RaxUpdateAdd()
{
  rax_update_value=0x25;
  SetRAX(3);
  rax_update_value+=GetRAX;
  return GetRAX;
}

I64 RaxUpdateSub()
{
  rax_update_value=0x25;
  SetRAX(3);
  rax_update_value-=GetRAX;
  return GetRAX;
}

I64 RaxUpdateXor()
{
  rax_update_value=0x25;
  SetRAX(3);
  rax_update_value^=GetRAX;
  return GetRAX;
}

I64 RaxUpdateAnd()
{
  static I64 value;
  value=0x25;
  SetRAX(3);
  value&=GetRAX;
  if (GetRAX!=3)
    return -1;
  return value;
}

I64 RaxUpdateOr()
{
  rax_update_array[1]=0x25;
  SetRAX(3);
  rax_update_array[1]|=GetRAX;
  return GetRAX;
}

I64 RaxUpdateUsed()
{
  rax_update_value=0x25;
  SetRAX(3);
  return rax_update_value+=GetRAX;
}

I64 RaxUpdateSmall()
{
  rax_update_small=0x7FFF;
  SetRAX(3);
  rax_update_small+=GetRAX;
  return GetRAX;
}

I64 RaxUpdateSmallUsed()
{
  rax_update_small=0x7FFF;
  SetRAX(3);
  return rax_update_small+=GetRAX;
}

I64 rax_update_result;
rax_update_result=RaxUpdateAdd;
"RU add %d %d\n",rax_update_result==3,rax_update_value==0x28;
rax_update_result=RaxUpdateSub;
"RU sub %d %d\n",rax_update_result==3,rax_update_value==0x22;
rax_update_result=RaxUpdateXor;
"RU xor %d %d\n",rax_update_result==3,rax_update_value==0x26;
"RU and %d\n",RaxUpdateAnd==1;
rax_update_result=RaxUpdateOr;
"RU or %d %d\n",rax_update_result==3,rax_update_array[1]==0x27;
rax_update_result=RaxUpdateUsed;
"RU used %d %d\n",rax_update_result==0x28,rax_update_value==0x28;
rax_update_result=RaxUpdateSmall;
"RU small %d %d\n",rax_update_result==3,rax_update_small==-32766;
rax_update_result=RaxUpdateSmallUsed;
"RU small used %d %d DONE\n",rax_update_result,rax_update_small;
