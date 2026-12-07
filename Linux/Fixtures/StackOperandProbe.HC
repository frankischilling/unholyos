I64 intrin_seen,intrin_global=0x2A;

I64 IntrinPushImmediate()
{
  I64 held;
  SetRAX(0x78);
  Push(7);
  held=GetRAX;
  intrin_seen=Pop;
  return held;
}

I64 IntrinPushRegister(I64 reg R12 value)
{
  I64 held;
  SetRAX(0x78);
  Push(value);
  held=GetRAX;
  intrin_seen=Pop;
  return held;
}

I64 IntrinPushGlobal()
{
  I64 held;
  SetRAX(0x78);
  Push(intrin_global);
  held=GetRAX;
  intrin_seen=Pop;
  return held;
}

I64 IntrinSetFlags()
{
  I64 held;
  SetRAX(0x78);
  SetRFlags(0x203);
  held=GetRAX;
  intrin_seen=GetRFlags;
  return held;
}

I64 intrin_rax;
intrin_rax=IntrinPushImmediate;
"PI imm %X %X\n",intrin_rax,intrin_seen;
intrin_rax=IntrinPushRegister(8);
"PI reg %X %X\n",intrin_rax,intrin_seen;
intrin_rax=IntrinPushGlobal;
"PI global %X %X\n",intrin_rax,intrin_seen;
intrin_rax=IntrinSetFlags;
"PI flags %X %X DONE\n",intrin_rax,intrin_seen&0x201;
