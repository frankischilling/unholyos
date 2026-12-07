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

"Compound call %X %X %X %X %X %X\n",CompoundCallAdd(3),CompoundCallSub(3),
      CompoundCallAnd(3),CompoundCallOr(3),CompoundCallXor(3),CompoundCallIndirect(3);
"Compound result %X %X DONE\n",CompoundCallUsed(3),CompoundCallOrder(3);
