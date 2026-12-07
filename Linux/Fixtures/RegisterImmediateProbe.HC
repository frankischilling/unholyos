I64 ImmediateSmall()
{
  I64 reg RSI target;
  I64 noreg incoming;
  SetRAX(83);
  target=7;
  incoming=GetRAX;
  return incoming*1000+target;
}

I64 ImmediateZero()
{
  I64 reg RDI target;
  I64 noreg incoming;
  SetRAX(83);
  target=0;
  incoming=GetRAX;
  return incoming*1000+target;
}

I64 ImmediateNeg()
{
  I64 reg R10 target;
  I64 noreg incoming;
  SetRAX(83);
  target=-128;
  incoming=GetRAX;
  return incoming*1000+target;
}

I64 ImmediateNarrow()
{
  I16 reg R12 target;
  I64 noreg incoming;
  SetRAX(83);
  target=65538;
  incoming=GetRAX;
  return incoming*100000+target;
}

I64 ImmediateWide()
{
  I64 reg R13 target;
  return target=0x123456789ABCDEF;
}

I64 ImmediateU32()
{
  U32 reg R15 target;
  I64 noreg incoming;
  SetRAX(83);
  target=0xFFFFFFFF;
  incoming=GetRAX;
  return incoming*0x100000000+target;
}

I64 ImmediateNeg32()
{
  I64 reg R14 target;
  I64 noreg incoming;
  SetRAX(83);
  target=-2147483648;
  incoming=GetRAX;
  return incoming*0x100000000+target;
}

I64 ImmediateFlags()
{
  I64 reg R12 target;
  I64 noreg flags;
  asm {
    MOV EAX,1
    TEST EAX,EAX
  }
  target=7;
  asm {
    PUSHFD
    POP RAX
  }
  flags=GetRAX;
  return target+100*(flags>>6&1);
}

"IR small %d\n",ImmediateSmall;
"IR zero %d\n",ImmediateZero;
"IR neg %d\n",ImmediateNeg;
"IR narrow %d\n",ImmediateNarrow;
"IR wide %d\n",ImmediateWide;
"IR u32 %d\n",ImmediateU32;
"IR neg32 %d\n",ImmediateNeg32;
"IR flags %d DONE\n",ImmediateFlags;
