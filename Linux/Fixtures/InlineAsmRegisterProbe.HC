I64i InlineAsmRegisterLeaf(I64i n)
{
  I64i reg RSI a=n+1,reg RDI b=n+2;
  return a+b;
}

I64i InlineAsmRegisterWalk(I64i *out)
{
  I64i reg RSI *dst=out,reg RDI d=2,reg R10 a=3,reg R11 b=5,
      reg R12 stride=8,reg R13 word=19,reg R14 e=7,reg R15 f=11;
  I64i mark=9;
  U8i *scratch=&mark;
  *scratch=7;
  asm {
    MOV U64 [RSI],R13
    ADD RSI,R12
    ADD RDI,R10
    ADD R11,R14
  }
  *dst=InlineAsmRegisterLeaf(d);
  dst(U8i *)+=stride;
  asm {
    MOV U64 [RSI],R11
  }
  return d+a+b+e+f+mark;
}

I64i InlineAsmRegisterParam(I64i reg RSI n)
{
  I64i noreg value;
  asm {
    MOV I64 &value[RBP],RSI
  }
  return value;
}

public I64i InlineAsmRegisterChecks()
{
  I64i data[3],checks=0;
  if (InlineAsmRegisterWalk(data)==45 &&
      data[0]==19 && data[1]==13 && data[2]==12)
    checks|=1;
  if (InlineAsmRegisterParam(0x1122334455667788)==0x1122334455667788)
    checks|=2;
  return checks;
}

#ifjit
"Inline asm registers %X DONE\n",InlineAsmRegisterChecks;
#endif
