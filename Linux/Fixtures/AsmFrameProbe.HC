// Inline assembly addresses stack slots directly. Here noreg forces the
// HolyC variable to use the same slot for subsequent reads and writes.
I64i AFArg(I64i x)
{
  asm {
    MOV RAX,123
    MOV U64 &x[RBP],RAX
  }
  return x;
}

I64i AFSaved(I64i noreg x)
{
  asm {
    MOV RAX,123
    MOV U64 &x[RBP],RAX
  }
  return x;
}

I64i AFLocal(I64i noreg x)
{
  I64i noreg a=4,b=11;
  asm {
    MOV RDX,U64 &x[RBP]
    MOV U64 &a[RBP],RDX
    MOV U64 &b[RBP],RDX
  }
  return a*100+b;
}

I64i AFRead(I64i x)
{
  I64i noreg a;
  x+=7;
  asm {
    MOV RCX,U64 &x[RBP]
    MOV U64 &a[RBP],RCX
  }
  return a*100+x;
}

I64i AFFar(I64i x)
{
  I64i noreg pad[20];
  I64i noreg a;
  pad[0]=7;
  x+=pad[0];
  asm {
    MOV EBX,U32 &x[RBP]
    MOV U64 &a[RBP],RBX
  }
  return a*100+x;
}

I64i AFShort(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV AX,U16 &x[RBP]
    MOV U16 &a[RBP],AX
    MOV U8 &x[RBP],AH
  }
  return a+x;
}

public I64i AFCheck()
{
  I64i n=0;
  if (AFArg(3)==3) n|=1;
  if (AFSaved(3)==123) n|=2;
  if (AFLocal(3)==311) n|=4;
  if (AFRead(3)==310) n|=8;
  if (AFFar(3)==310) n|=16;
  if (AFShort(0x1234)==0x246F) n|=32;
  return n;
}

#ifjit
U0 AsmFrameProbe()
{
  I64 bits=AFCheck,loaded=0;
  U8 *source="::/AsmFrameProbe.HC",*module="B:/AsmFrame.BIN.Z";
  U8 *code=&AFRead;
  CHash *entry;
  // OptPass6 places the product in R8 when the addend is already in RSI.
  if (!MemCmp(code+25,"\x4C\x8B\x45\xF8\x4D\x6B\xC0\x64\x49\x8B\xC0",11))
    bits|=64;
  if (!FileFind(source)) source="B:/AsmFrameProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("AFCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Frame moves %X %X DONE\n",bits,loaded;
}
AsmFrameProbe;
#endif
