// Like the narrow loads in Terry A. Davis's Kernel/KUtils.HC, these
// instructions read the stack argument even when HolyC updates a register.
I64i AMZero(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOVZX RAX,U8 &x[RBP]
    MOVZX RCX,U16 &x[RBP]
    ADD RAX,RCX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMSign(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOVSX RAX,U8 &x[RBP]
    MOVSX RDX,U16 &x[RBP]
    ADD RAX,RDX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMCarry(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOV RAX,10
    STC
    ADC RAX,U64 &x[RBP]
    SBB U64 &x[RBP],RAX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMByte(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV AH,U8 &x[RBP]
    ADD AH,5
    MOV BL,AH
    XOR BL,1
    MOV U8 &a[RBP],BL
    MOV U8 &x[RBP],0
  }
  return x+a;
}

I64i AMWord(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV DX,0x1234
    ADD DX,U16 &x[RBP]
    SUB DX,0x1200
    MOV U16 &x[RBP],0xC149
    MOV U16 &a[RBP],DX
  }
  return x+a;
}

I64i AMLiteral(I64i x)
{
  x+=7;
  asm {
    MOV U64 &x[RBP],0x338949
    ADD U32 &x[RBP],1234
    SUB U64 &x[RBP],1
  }
  return x;
}

I64i AMShift(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOV CL,2
    SHL U64 &x[RBP],CL
    ROR U16 &x[RBP],1
    MOV RDX,U64 &x[RBP]
    MOV U64 &a[RBP],RDX
  }
  return x+a;
}

I64i AMUnary(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    INC U64 &x[RBP]
    NEG U64 &x[RBP]
    MOV RAX,U64 &x[RBP]
    NOT RAX
    DEC RAX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMMul(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOV RAX,5
    IMUL2 RAX,U64 &x[RBP]
    IMUL2 RAX,3
    IMUL2 RAX,256
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMDiv(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOV RAX,16
    MUL U64 &x[RBP]
    CQO
    IDIV U64 &x[RBP]
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMExchange(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOV RDX,55
    XCHG U64 &x[RBP],RDX
    XCHG RAX,RDX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i AMSwap(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOVSXD RAX,U32 &x[RBP]
    // The original /R form has no +R, so this swaps EAX.
    BSWAP ECX
    SHR EAX,24
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

public I64i AMChecks()
{
  I64i n=0;
  if (AMZero(0x1234)==0x24A3) n|=1;
  if (AMSign(0xFFFF)==0x10004) n|=2;
  if (AMCarry(3)==24) n|=4;
  if (AMByte(3)==19) n|=8;
  if (AMWord(3)==65) n|=16;
  if (AMLiteral(3)==10) n|=32;
  if (AMShift(3)==16) n|=64;
  if (AMUnary(3)==12) n|=128;
  if (AMMul(3)==11530) n|=256;
  if (AMDiv(3)==26) n|=512;
  if (AMExchange(3)==13) n|=1024;
  if (AMSwap(3)==13) n|=2048;
  return n;
}

#ifjit
U0 AsmMathProbe()
{
  I64 bits=AMChecks,loaded=0;
  U8 *source="::/AsmMathProbe.HC",*module="B:/AsmMath.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/AsmMathProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("AMChecks",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Frame arithmetic %X %X DONE\n",bits,loaded;
}
AsmMathProbe;
#endif
