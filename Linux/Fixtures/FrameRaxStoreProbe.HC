I64 FrameWord()
{
  I64 noreg target;
  SetRAX(0x1234FFED);
  target=GetRAX;
  return GetRAX;
}

I64 FrameNarrow()
{
  I16 noreg target;
  I64 noreg incoming;
  SetRAX(0x1234FFED);
  target=GetRAX;
  incoming=GetRAX;
  return (incoming<<16)|target(U16);
}

I64 FrameConsumed()
{
  U32 noreg target;
  SetRAX(0x12345678F1234567);
  return target=GetRAX;
}

I64 FrameArray()
{
  I16 values[2];
  I64 noreg incoming;
  values[0]=0x100;
  SetRAX(0x1234FFED);
  values[1]=GetRAX;
  incoming=GetRAX;
  return (incoming<<16)|(values[0]+values[1]);
}

I64 FrameFloat()
{
  F64 noreg target;
  SetRAX(7);
  target=GetRAX;
  return GetRAX;
}

"FS word %d\n",FrameWord;
"FS narrow %d\n",FrameNarrow;
"FS consumed %d\n",FrameConsumed;
"FS array %d\n",FrameArray;
"FS float %d DONE\n",FrameFloat;
