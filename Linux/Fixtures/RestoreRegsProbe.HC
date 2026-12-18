// Processor register destinations in Terry A. Davis's Compiler/OptPass789A.HC.
I64 RestoreFrame()
{
  U8 noreg *p=GetRBP;
  SetRAX(0x101);
  SetRBP(p);
  return GetRAX;
}

I64 RestoreStack()
{
  U8 noreg *p=GetRSP;
  SetRAX(0x102);
  SetRSP(p);
  return GetRAX;
}

I64 RestoreFrameReg()
{
  U8 reg *p=GetRBP;
  SetRAX(0x103);
  SetRBP(p);
  return GetRAX;
}

I64 RestoreStackReg()
{
  U8 reg *p=GetRSP;
  SetRAX(0x104);
  SetRSP(p);
  return GetRAX;
}

"RF frame %X\n",RestoreFrame;
"RF stack %X\n",RestoreStack;
"RF frame reg %X\n",RestoreFrameReg;
"RF stack reg %X DONE\n",RestoreStackReg;
