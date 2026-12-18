// Terry A. Davis's GrAsm.HC tests attribute bits on the stack.
// KUtils.HC uses conditional moves and PageTables.HC uses SHRD with CL.
I64i BFTest(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    BT U64 &x[RBP],0
    SETC U8 &a[RBP]
  }
  return x+a;
}

I64i BFBits(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    BTS U32 &x[RBP],3
    BTR U16 &x[RBP],1
    BTC U64 &x[RBP],0
    MOV RAX,U64 &x[RBP]
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFIndex(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV RAX,U64 &x[RBP]
    MOV ECX,1
    BTC RAX,RCX
    BTR RAX,RCX
    BTS RAX,RCX
    BT RAX,RCX
    ADC RAX,0
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFScan(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    BSF RCX,U64 &x[RBP]
    BSR EAX,U32 &x[RBP]
    ADD EAX,ECX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFMove(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV RAX,6
    CMP RAX,U64 &x[RBP]
    CMOVG RAX,U64 &x[RBP]
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFWord(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV EAX,6
    MOV BX,U16 &x[RBP]
    CMP BX,AX
    CMOVB AX,BX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFDouble(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV CL,1
    XOR EDX,EDX
    MOV EAX,U32 &x[RBP]
    SHRD EAX,EDX
    SHLD EAX,EDX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFShift(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV CL,1
    XOR EDX,EDX
    SHLD U64 &x[RBP],RDX
    MOV RAX,U64 &x[RBP]
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFFlags(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV EAX,U32 &x[RBP]
    TEST AL,1
    LAHF
    XOR ECX,ECX
    SAHF
    SETNZ CL
    MOV U64 &a[RBP],RCX
  }
  return x+a;
}

I64i BFLiteral(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV EAX,U32 &x[RBP]
    TEST AX,1
    SETNZ U8 &a[RBP]
    TEST EAX,8
    SETZ U8 &a+1[RBP]
  }
  return x+a;
}

I64i BFAdd(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV RAX,4
    XADD U64 &x[RBP],RAX
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFExchange(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV EAX,3
    MOV ECX,8
    CMPXCHG U32 &x[RBP],ECX
    MOV EAX,U32 &x[RBP]
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFAtomic(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    LOCK
    BTC U64 &x[RBP],0
    MOV RAX,U64 &x[RBP]
    MOV U64 &a[RBP],RAX
  }
  return x+a;
}

I64i BFByte(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV AH,5
    LOCK
    XADD U8 &x[RBP],AH
    MOV U8 &a[RBP],AH
  }
  return x+a;
}

I64i BFCompare(I64i x)
{
  I64i noreg a=0;
  x+=7;
  asm {
    MOV AX,3
    MOV CX,8
    LOCK
    CMPXCHG U16 &x[RBP],CX
    SETZ U8 &a[RBP]
  }
  return x+a;
}

public I64i BFChecks()
{
  I64i n=0;
  if (BFTest(3)==11) n|=1;
  if (BFBits(1)==16) n|=2;
  if (BFIndex(3)==14) n|=4;
  if (BFScan(12)==24) n|=8;
  if (BFMove(3)==13) n|=16;
  if (BFWord(3)==13) n|=32;
  if (BFDouble(3)==12) n|=64;
  if (BFShift(3)==16) n|=128;
  if (BFFlags(3)==11) n|=256;
  if (BFLiteral(3)==267) n|=512;
  if (BFAdd(3)==13) n|=1024;
  if (BFExchange(3)==18) n|=2048;
  if (BFAtomic(3)==12) n|=4096;
  if (BFByte(3)==13) n|=8192;
  if (BFCompare(3)==11) n|=16384;
  return n;
}

#ifjit
U0 AsmBitsProbe()
{
  I64 bits=BFChecks,loaded=0;
  U8 *source="::/AsmBitsProbe.HC",*module="B:/AsmBits.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/AsmBitsProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("BFChecks",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Bit flags %X %X DONE\n",bits,loaded;
}
AsmBitsProbe;
#endif
