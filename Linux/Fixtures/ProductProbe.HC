// Compiler/BackA.HC, ICMul and ICMulEqu, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c.
_intern 0x6F I64i ProdRAX();

I64i ProdSigned(I64i reg R12 x,I64i reg RSI y)
{
  return x*y;
}

U64i ProdUnsigned(U64i noreg x,U64i noreg y)
{
  return x*y;
}

U64i ProdLiteral(U64i reg RSI n)
{
  return n*7;
}

I64i ProdShort(I64i reg RSI n)
{
  return n*7;
}

I64i ProdArg(I64i noreg n)
{
  return n;
}

I64i ProdPair(I64i reg RSI n)
{
  return ProdArg(n)*ProdArg(3);
}

U64i ProdMixed(U64i reg R11 n)
{
  return ProdArg(-1)*n;
}

U64i ProdStore(U64i reg RDI *p,U64i reg RSI n)
{
  return *p*=n;
}

I64i ProdStoreShort(I64i reg R12 n)
{
  return n*=257;
}

U64i ProdFrame(U64i noreg n)
{
  n*=7;
  return n;
}

I64i ProdOuter(I64i reg RSI n)
{
  return ProdArg(5)+ProdArg(n)*ProdArg(3);
}

public I64i ProdCheck()
{
  I64i bits=0,lo,hi;
  U64i noreg word=-1;
  asm { MOV EDX,42 }
  lo=ProdSigned(-11,7);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==-77 && hi==-1) bits|=1;
  asm { MOV EDX,42 }
  lo=ProdUnsigned(-1,-1);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==1 && hi==-2) bits|=2;
  asm { MOV EDX,42 }
  lo=ProdLiteral(-1);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==-7 && hi==6) bits|=4;
  asm { MOV EDX,42 }
  lo=ProdShort(-1);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==-7 && hi==42) bits|=8;
  asm { MOV EDX,42 }
  lo=ProdPair(0x7FFFFFFFFFFFFFFF);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==0x7FFFFFFFFFFFFFFD && hi==1) bits|=16;
  asm { MOV EDX,42 }
  lo=ProdMixed(7);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==-7 && hi==6) bits|=32;
  lo=ProdStore(&word,9);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (word==-9 && lo==-9 && hi==8) bits|=64;
  asm { MOV EDX,42 }
  lo=ProdStoreShort(-2);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==-514 && hi==42) bits|=128;
  lo=ProdFrame(-1);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==-7 && hi==6) bits|=256;
  lo=ProdOuter(0x7FFFFFFFFFFFFFFF);
  asm { MOV RAX,RDX }
  hi=ProdRAX;
  if (lo==0x8000000000000002 && hi==1) bits|=512;
  return bits;
}

#ifjit
U0 ProdProbe()
{
  I64 bits=ProdCheck,loaded=0;
  U8 *source="::/ProductProbe.HC",*module="B:/Product.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/ProductProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("ProdCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Product halves %X %X DONE\n",bits,loaded;
}
ProdProbe;
#endif
