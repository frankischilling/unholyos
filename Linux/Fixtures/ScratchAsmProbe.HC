// The clock sequence comes from Compiler/Templates.HC in TempleOS.
I64i ScratchClock(I64i noreg seed)
{
  I64i keep=seed+2;
  asm {
    RDTSC
    SHL RDX,32
    ADD RAX,RDX
  }
  return keep*2;
}

I64i ScratchLeaf(I64i noreg seed)
{
  I64i keep=seed+3;
  asm {
    XOR EAX,EAX
    CPUID
  }
  return keep*3;
}

I64i ScratchMath(I64i noreg seed)
{
  I64i keep=seed+4;
  asm {
    MOV RAX,0x1122334455667788
    MOV EDX,7
    SHL RDX,2
    ADD RAX,RDX
    MOV RCX,RAX
    XOR RBX,RBX
    CMP RCX,RAX
  }
  return keep*4;
}

public I64i ScratchCalls()
{
  I64i bits=0;
  if (ScratchClock(19)==42) bits|=1;
  if (ScratchLeaf(11)==42) bits|=2;
  if (ScratchMath(8)==48) bits|=4;
  return bits;
}

#ifjit
Bool ScratchLocal(U8 *name)
{
  CHashFun *fun=HashFind(name,Fs->hash_table,HTT_FUN);
  CMemberLst *m=MemberFind("keep",fun),*seed=MemberFind("seed",fun);
  U8 *p=HashVal(fun);
  return m && m->reg==6 && fun->used_reg_mask&(1<<m->reg) &&
      !MemCmp(p+9,"\x48\x8B\x75\x10\x48\x83\xC6",7) &&
      seed && !(0<=seed->reg<16);
}

U0 ScratchProbe()
{
  I64 bits=ScratchCalls,loaded=0;
  U8 *source="::/ScratchAsmProbe.HC",*module="B:/Scratch.BIN.Z",*code=&ScratchCalls;
  CHash *entry;
  if (ScratchLocal("ScratchClock")) bits|=8;
  if (ScratchLocal("ScratchLeaf")) bits|=16;
  if (ScratchLocal("ScratchMath")) bits|=32;
  if (!MemCmp(code+18,"\x4C\x8B\xC0\x49\x83\xF8\x2A",7)) bits|=64;
  if (!FileFind(source)) source="B:/ScratchAsmProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("ScratchCalls",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Scratch locals %X %X DONE\n",bits,loaded;
}
ScratchProbe;
#endif
