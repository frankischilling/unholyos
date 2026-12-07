I64 FrameLiteralNarrow()
{
  I16 noreg target;
  I64 noreg incoming;
  SetRAX(83);
  target=65538;
  incoming=GetRAX;
  return 1000*incoming+target;
}

I64 FrameLiteralWide()
{
  I64 noreg target;
  I64 noreg incoming;
  SetRAX(83);
  target=0x123456789ABCDEF;
  incoming=GetRAX;
  return incoming+target;
}

I64 FrameLiteralPos32()
{
  I64 noreg target;
  I64 noreg incoming;
  SetRAX(83);
  target=0x80000000;
  incoming=GetRAX;
  return incoming+target;
}

I64 FrameLiteralNeg32()
{
  I64 noreg target;
  I64 noreg incoming;
  SetRAX(83);
  target=-2147483648;
  incoming=GetRAX;
  return incoming+target;
}

I64 FrameLiteralConsumed()
{
  I16 noreg target;
  return target=65538;
}

"FI narrow %d\n",FrameLiteralNarrow;
"FI wide %d\n",FrameLiteralWide;
"FI pos32 %d\n",FrameLiteralPos32;
"FI neg32 %d\n",FrameLiteralNeg32;
"FI consumed %d DONE\n",FrameLiteralConsumed;
