F64 FloatPoolScale(F64 x)
{
  return x*3.25+5.5;
}

F64 FloatPoolSub(F64 x,F64 y)
{
  return 3.25-(x+y);
}

F64 FloatPoolDiv(F64 x,F64 y)
{
  return 11.75/(x-y);
}

F64 FloatPoolMany(F64 x)
{
  // Use more than one block of literals and repeat a value from the first.
  if (x==0.25) "FP pool string\n";
  return x+2.25+3.25+4.25+5.25+6.25+7.25+8.25+9.25+10.25+
      11.25+12.25+13.25+14.25+15.25+16.25+17.25+18.25+19.25+2.25;
}

// Compare the bits produced by the reference decimal lexer and arithmetic.
"FP pool %d %d %d %d DONE\n",FloatPoolScale(4.0)(U64)==0x4032800000000000,
    FloatPoolSub(1.0,2.0)(U64)==0x3FD0000000000008,
    FloatPoolDiv(25.5,2.0)(U64)==0x3FE0000000000001,
    FloatPoolMany(0.25)(U64)==0x4068800000000001;
