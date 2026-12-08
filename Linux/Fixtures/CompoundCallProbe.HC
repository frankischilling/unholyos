I64 CompoundCallInput(I64 n)
{
  return n;
}

I64 CompoundCallRAX()
{
  return GetRAX;
}

I64 CompoundCallAdd(I64 n)
{
  I64 reg R12 value=11;
  value+=CompoundCallInput(n);
  return CompoundCallRAX;
}

I64 CompoundCallSub(I64 n)
{
  I64 reg R12 value=11;
  value-=CompoundCallInput(n);
  return CompoundCallRAX;
}

I64 CompoundCallAnd(I64 n)
{
  I64 reg R12 value=11;
  value&=CompoundCallInput(n);
  return CompoundCallRAX;
}

I64 CompoundCallOr(I64 n)
{
  I64 reg R12 value=11;
  value|=CompoundCallInput(n);
  return CompoundCallRAX;
}

I64 CompoundCallXor(I64 n)
{
  I64 reg R12 value=11;
  value^=CompoundCallInput(n);
  return CompoundCallRAX;
}

I64 CompoundCallIndirect(I64 n)
{
  I64 noreg (*fn)(I64 arg);
  I64 reg R12 value=11;
  fn=&CompoundCallInput;
  value+=fn(n);
  return CompoundCallRAX;
}

I64 CompoundCallUsed(I64 n)
{
  I64 reg R12 value=11;
  return value+=CompoundCallInput(n);
}

I64 CompoundCallOrder(I64 n)
{
  I64 reg R12 value=11;
  value+=CompoundCallInput(value+=n);
  return value;
}

I64 CompoundMemory(I64 reg RDI *values,I64 reg R12 index,I64 reg R10 n)
{
  I64 noreg slot=18,noreg incoming;
  SetRAX(83);
  slot+=n;
  values[index]-=n;
  values[2]&=n;
  values[3]|=n;
  values[4]^=n;
  incoming=GetRAX;
  return incoming<<8|slot;
}

"Compound call %X %X %X %X %X %X\n",CompoundCallAdd(3),CompoundCallSub(3),
      CompoundCallAnd(3),CompoundCallOr(3),CompoundCallXor(3),CompoundCallIndirect(3);
"Compound result %X %X\n",CompoundCallUsed(3),CompoundCallOrder(3);
I64 compound_values[5]={5,17,14,8,10},compound_result;
compound_result=CompoundMemory(compound_values,1,3);
"Compound memory %X %d %d %d %d %d DONE\n",compound_result,
      compound_values[0],compound_values[1],compound_values[2],
      compound_values[3],compound_values[4];
