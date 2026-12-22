// Terry A. Davis's Compiler/BackA.HC and BackC.HC, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c
_intern 0x6F I64i OpAcc();
I64i op_slot,op_src;

I64i OpAdd(I64i reg R11 x,I64i noreg y)
{
  asm { MOV EAX,71 }
  x+=y;
  return OpAcc+x;
}

I64i OpSub(I64i noreg x,I64i noreg y)
{
  asm { MOV EAX,72 }
  x-=y;
  return OpAcc+x;
}

I64i OpMask(I64i noreg y)
{
  asm { MOV EAX,73 }
  op_slot&=y;
  return OpAcc;
}

I64i OpOr(I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EAX,74 }
  p[i]|=op_src;
  return OpAcc;
}

I64i OpXor(I64i reg R10 x,I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EAX,75 }
  x^=p[i];
  return OpAcc+x;
}

I64i OpCounter(I64i noreg x)
{
  x+=op_src;
  asm { MOV RAX,RCX }
  return OpAcc;
}

I64i OpSigned(I64i noreg x,I8i noreg y)
{
  asm { MOV EAX,76 }
  x-=y;
  return OpAcc+x;
}

I64i OpUnsigned(I64i reg R11 x,U16i noreg y)
{
  x|=y;
  asm { MOV RAX,RCX }
  return OpAcc;
}

I64i OpPtr(I64i reg RDI *p,I64i reg RSI y)
{
  asm { MOV EAX,77 }
  *p+=y;
  return OpAcc;
}

I64i OpPtrResult(I64i reg RDI *p,I64i noreg y)
{
  *p-=y;
  asm { MOV RAX,RBX }
  return OpAcc;
}

I64i OpByte(I8i reg RDI *p,I64i reg R11 y) {return p[1]+=y;}
I64i OpWord(U16i reg RDI *p,I64i noreg y) {return p[1]-=y;}
I64i OpDword(I32i noreg x,I64i reg R10 y) {return x^=y;}
I64i OpByteReg(I8i reg R10 x,I64i reg R11 y) {return x+=y;}

I64i OpByteStore(I8i reg RDI *p,I64i reg R10 y)
{
  p[1]+=y;
  asm { MOV RAX,RCX }
  return OpAcc;
}

I64i OpByteInput(I8i reg RDI *p,I16i noreg y)
{
  p[1]^=y;
  return OpAcc;
}

I64i OpUsed(I64i noreg x,I64i reg R10 y) {return x+=y;}
I64i OpRip(I64i reg R11 x) {return x-=op_src;}
I64i OpBoth() {return op_slot|=op_src;}
I64i OpIndex(I64i reg RDI *p,I64i reg RSI i) {return p[i]^=p[0];}
I64i OpNarrow(I64i reg R10 x,I8i noreg y) {return x&=y;}
I64i OpSame(I64i reg R11 x) {return x+=x;}
I64i OpAlias(I64i reg RDI *p) {return p[1]-=p[1];}

I64i OpForward(I64i noreg x,I64i reg R11 y)
{
  I64i reg R10 z;
  asm { MOV EAX,78 }
  z=x+=y;
  return OpAcc+z;
}

I64i OpInput(I64i v)
{
  op_src++;
  return v;
}

I64i OpCall(I64i noreg x)
{
  x+=OpInput(17);
  return OpAcc+x;
}

I64i OpChanged()
{
  op_src+=OpInput(18);
  return OpAcc;
}

I64i OpDest(I64i reg R10 x,I64i noreg y)
{
  asm { MOV EAX,79 }
  op_slot=x^=y;
  return OpAcc+x;
}

I64i OpFrame(I64i noreg x,I64i noreg y)
{
  I64i noreg z;
  asm { MOV EAX,80 }
  z=x|=y;
  return OpAcc+z;
}

I64i OpTwoWidths(I8i reg RDI *p,I64i reg R10 y)
{
  I16i noreg z;
  z=p[1]+=y;
  return z;
}

I64i OpSource(I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EDX,81 }
  op_slot^=p[i];
  asm { MOV RAX,RDX }
  return OpAcc;
}

I64i OpCarry(U64i noreg x,U64i noreg y)
{
  x+=y;
  asm { SBB RAX,RAX }
  return OpAcc;
}

I64i OpByteCall(I8i noreg x)
{
  x+=OpInput(19);
  asm { MOV RAX,RCX }
  return OpAcc;
}

public I64i OperandUpdateCheck()
{
  I64i noreg a[2];
  I64i res=0;
  if (OpAdd(8,3)==82) res|=1;
  if (OpSub(8,3)==77) res|=2;
  op_slot=15;
  if (OpMask(6)==73 && op_slot==6) res|=4;
  op_src=5;
  a[0]=99;
  a[1]=8;
  if (OpOr(a,1)==74 && a[1]==13 && a[0]==99) res|=8;
  if (OpXor(6,a,1)==86) res|=16;
  if (OpCounter(4)==5) res|=32;
  if (OpSigned(8,-3)==87) res|=64;
  if (OpUnsigned(7,0xFFEE)==0xFFEE) res|=128;
  if (OpPtr(a,3)==3 && a[0]==102) res|=256;
  if (OpPtrResult(a,2)==100 && a[0]==100) res|=512;
  a[0]=0xAABB7F55;
  if (OpByte(a,2)==129 && a[0]==0xAABB8155) res|=1024;
  if (OpWord(a,0xAABC)==-1 && a[0]==0xFFFF8155) res|=2048;
  if (OpDword(-1,0x100000000)==-0x100000001) res|=4096;
  if (OpByteReg(127,1)==128) res|=8192;
  a[0]=0xAB7F00;
  if (OpByteStore(a,2)==129 && a[0]==0xAB8100) res|=16384;
  if (OpByteInput(a,-1)==-1 && a[0]==0xAB7E00) res|=32768;
  if (OpUsed(4,9)==13) res|=0x10000;
  if (OpRip(9)==4) res|=0x20000;
  if (OpBoth==7 && op_slot==7) res|=0x40000;
  a[0]=11;
  a[1]=7;
  if (OpIndex(a,1)==12 && a[1]==12 && a[0]==11) res|=0x80000;
  if (OpNarrow(0x100000007,-2)==0x100000006) res|=0x100000;
  if (OpSame(3)==6) res|=0x200000;
  if (!OpAlias(a) && !a[1]) res|=0x400000;
  if (OpForward(9,4)==91) res|=0x800000;
  if (OpCall(3)==37 && op_src==6) res|=0x1000000;
  if (OpChanged==18 && op_src==25) res|=0x2000000;
  if (OpDest(12,5)==88 && op_slot==9) res|=0x4000000;
  if (OpFrame(6,3)==87) res|=0x8000000;
  // OptIC4 forwards the LEA as a qword result. Leave room for the
  // second store at byte offset one, including the low byte of a[1].
  a[0]=0xAABBCCDDEE007F00;
  a[1]=0x1234;
  if (OpTwoWidths(a,3)==130 && a[0]==0x8200 && a[1]==0x1200) res|=0x10000000;
  a[1]=10;
  if (OpSource(a,1)==81 && op_slot==3) res|=0x20000000;
  if (OpCarry(-1,1)==-1 && !OpCarry(2,3)) res|=0x40000000;
  if (OpByteCall(123)==142 && op_src==26) res|=0x80000000;
  return res;
}

#ifjit
U0 OperandUpdateProbe()
{
  I64 result=OperandUpdateCheck,loaded=0;
  U8 *source="::/OperandUpdateProbe.HC",*module="B:/OpUp.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/OperandUpdateProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("OperandUpdateCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Operand updates %X %X DONE\n",result,loaded;
}
OperandUpdateProbe;
#endif
