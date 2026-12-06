I64 comparison_trace;

I64 ComparisonInt(I64 digit,I64 value)
{
  comparison_trace=10*comparison_trace+digit;
  return value;
}

F64 ComparisonFloat(I64 digit,F64 value)
{
  comparison_trace=10*comparison_trace+digit;
  return value;
}

I64 ComparisonRegisters(I64 reg lo,I64 reg n,I64 reg hi)
{
  I64 checks=0;
  if (lo<=n<hi) checks|=1;
  if (!(lo<n<n--) && n==2) checks|=2;
  return checks;
}

I64 ComparisonUnsigned(U64 reg lo,U64 reg n,U64 reg hi)
{
  if (lo<n<hi)
    return TRUE;
  return FALSE;
}

I64 ComparisonUnordered()
{
  I64 noreg checks=0,result;
  F64 q,offset=0.5;
  U64 *bits=&q;
  *bits=0x7FF8000000001234;

  comparison_trace=0;
  if (!(ComparisonFloat(1,q)<ComparisonFloat(2,0.5)<
        ComparisonFloat(3,3.5)) && comparison_trace==12) checks|=1;

  comparison_trace=0;
  if (ComparisonFloat(1,q)>ComparisonFloat(2,0.5)<
      ComparisonFloat(3,3.5) && comparison_trace==123) checks|=2;

  comparison_trace=0;
  result=ComparisonFloat(1,q)<ComparisonFloat(2,0.5)<ComparisonFloat(3,3.5);
  if (result && comparison_trace==123) checks|=4;

  comparison_trace=0;
  if (!(ComparisonFloat(1,0.5)<q+offset<ComparisonFloat(3,3.5)) &&
      comparison_trace==13) checks|=8;

  return checks;
}

I64 ComparisonPrecision()
{
  F64 one=1.0,delta;
  U64 *bits=&delta;
  *bits=0x3CA0000000000000;
  comparison_trace=0;
  if (ComparisonFloat(1,1.0)<one+delta<=ComparisonFloat(3,1.0))
    return comparison_trace==13;
  return FALSE;
}

I64 ComparisonEquality()
{
  I64 noreg checks=0;
  F64 negative_zero;
  U64 *bits=&negative_zero;
  *bits=0x8000000000000000;

  comparison_trace=0;
  if (ComparisonInt(1,4)==ComparisonInt(2,4)==ComparisonInt(3,4) &&
      comparison_trace==123) checks|=1;

  comparison_trace=0;
  if (!(ComparisonInt(1,4)!=ComparisonInt(2,4)!=ComparisonInt(3,7)) &&
      comparison_trace==12) checks|=2;

  comparison_trace=0;
  if (!(ComparisonFloat(1,0.0)==ComparisonFloat(2,negative_zero)==
        ComparisonFloat(3,negative_zero)) && comparison_trace==12) checks|=4;

  return checks;
}

U0 ComparisonBranchProbe()
{
  I64 noreg checks=0,result;
  comparison_trace=0;
  if (ComparisonInt(1,9)<ComparisonInt(2,2)<ComparisonInt(3,4))
    return;
  if (comparison_trace==12) checks|=1;

  comparison_trace=0;
  if (ComparisonInt(1,1)<ComparisonInt(2,2)<ComparisonInt(3,4) &&
      comparison_trace==123) checks|=2;

  comparison_trace=0;
  result=ComparisonInt(1,9)<ComparisonInt(2,2)<ComparisonInt(3,4);
  if (!result && comparison_trace==123) checks|=4;

  comparison_trace=0;
  if (ComparisonInt(1,1)<ComparisonInt(2,8)<ComparisonInt(3,4)<ComparisonInt(4,9))
    return;
  if (comparison_trace==123) checks|=8;

  comparison_trace=0;
  if (!(ComparisonInt(1,9)<ComparisonInt(2,2)<ComparisonInt(3,4)) &&
      comparison_trace==12) checks|=16;

  comparison_trace=0;
  if (ComparisonFloat(1,9.0)<ComparisonFloat(2,2.0)<ComparisonFloat(3,4.0))
    return;
  if (comparison_trace==12) checks|=32;

  comparison_trace=0;
  if (ComparisonInt(1,9)<ComparisonInt(2,2)<ComparisonFloat(3,4.0))
    return;
  if (comparison_trace==12) checks|=64;

  comparison_trace=0;
  if (ComparisonInt(1,2)>ComparisonInt(2,1)>=ComparisonInt(3,1) &&
      comparison_trace==123) checks|=128;

  if (ComparisonRegisters(1,3,5)==3) checks|=256;
  if (ComparisonUnsigned(0x8000000000000000,0x8000000000000001,
                         0x8000000000000002) &&
      !ComparisonUnsigned(U64_MAX,0,1)) checks|=512;

  result=ComparisonUnordered;
  if (result==15) checks|=1024;
  else "Unordered %X\n",result;
  result=ComparisonEquality;
  if (result==7) checks|=2048;
  else "Equality %X\n",result;
  if (ComparisonPrecision) checks|=4096;

  "Comparison branches %X DONE\n",checks;
}
ComparisonBranchProbe;
