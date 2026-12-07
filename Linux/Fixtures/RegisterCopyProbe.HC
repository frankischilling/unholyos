I64 RegisterCopyDiscard(I64 reg RDI source)
{
  I64 reg RSI target;
  I64 noreg incoming;
  SetRAX(83);
  target=source;
  incoming=GetRAX;
  return incoming*1000+target;
}

I64 RegisterCopySelf(I64 reg RSI value)
{
  SetRAX(71);
  value=value;
  return GetRAX;
}

I64 RegisterCopyNarrow(I64 reg RDI source)
{
  I16 reg RSI target;
  I64 noreg incoming;
  SetRAX(83);
  target=source;
  incoming=GetRAX;
  return incoming*100000+target;
}

I64 RegisterCopyUsed(I64 reg RDI source)
{
  I64 reg RSI target;
  return target=source;
}

"RC discard %d\n",RegisterCopyDiscard(8);
"RC self %d\n",RegisterCopySelf(9);
"RC narrow %d\n",RegisterCopyNarrow(65538);
"RC used %d DONE\n",RegisterCopyUsed(47);
