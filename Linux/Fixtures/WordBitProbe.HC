// Terry A. Davis's OptPass5 tests MDF_IMM on the U16 CICType field.
U8 *word_bit_source=
    "class WordPair {U16 kind,other; I32 disp;};\n"
    "WordPair word_pair;\n"
    "I64 WordFrame(U16 noreg x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (x&0x100) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordSign(I16 noreg x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (0x8000&x) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordMember(WordPair reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (!(p->kind&0x200)) return GetRAX+1;\n"
    "  return GetRAX;\n"
    "}\n"
    "I64 WordGlobal()\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (word_pair.kind&0x400) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordIndex(U16 reg R13 *p,I64 reg R12 i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (p[i]&0x800) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordCarry(U16 noreg x)\n"
    "{\n"
    "  if (x&0x1000) return GetRFlags&1;\n"
    "  return (GetRFlags&1)+2;\n"
    "}\n"
    "I64 WordUpper(WordPair reg RDI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (p->kind&0x10000) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordByte(WordPair reg RDI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (p->kind.u8[0]&0x100) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordHigh(WordPair reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (p->kind&0x100000000) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 WordReg(U16 reg RSI x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (x&0x100000000) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "public I64 WordChecks()\n"
    "{\n"
    "  I64 noreg bits=0;\n"
    "  U16 a[4];\n"
    "  a[0]=0; a[1]=0x800; a[2]=a[3]=0;\n"
    "  if (WordFrame(256)==42) bits|=1;\n"
    "  if (WordFrame(7)==43) bits|=2;\n"
    "  if (WordSign(-1)==42) bits|=4;\n"
    "  if (WordSign(32767)==43) bits|=8;\n"
    "  word_pair.kind=0x700; word_pair.other=1;\n"
    "  if (WordMember(&word_pair)==42) bits|=16;\n"
    "  if (WordGlobal==42) bits|=32;\n"
    "  if (WordUpper(&word_pair)==42) bits|=64;\n"
    "  if (WordByte(&word_pair)==42) bits|=128;\n"
    "  word_pair.kind=0; word_pair.other=0;\n"
    "  if (WordMember(&word_pair)==43) bits|=256;\n"
    "  if (WordGlobal==43) bits|=512;\n"
    "  if (WordUpper(&word_pair)==43) bits|=1024;\n"
    "  if (WordByte(&word_pair)==43) bits|=2048;\n"
    "  if (WordIndex(a,1)==42) bits|=4096;\n"
    "  if (WordIndex(a,0)==43) bits|=8192;\n"
    "  if (WordCarry(4096)==1) bits|=16384;\n"
    "  if (WordCarry(0)==2) bits|=32768;\n"
    "  word_pair.kind=1; word_pair.disp=0;\n"
    "  if (WordHigh(&word_pair)==42) bits|=65536;\n"
    "  word_pair.kind=0; word_pair.disp=1;\n"
    "  if (WordHigh(&word_pair)==43) bits|=131072;\n"
    "  if (WordReg(1)==42) bits|=262144;\n"
    "  if (WordReg(0)==43) bits|=524288;\n"
    "  return bits;\n"
    "}\n";

I64 WordResult(I64 kind)
{
  CHashSrcSym *sym=HashFind("WordChecks",Fs->hash_table,kind);
  I64 (*f)();
  if (!sym || !(f=HashVal(sym))) return -1;
  return f();
}

U0 WordBitProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Word.HC",word_bit_source,StrLen(word_bit_source))) return;
  ExeFile2("B:/Word.HC");
  jit=WordResult(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/Word.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Word.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Word.PRJ","B:/Word","B:/Word.BIN.Z") ||
      !Load("B:/Word.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Word");
  "Word bits %X %X DONE\n",jit,WordResult(HTT_EXPORT_SYS_SYM);
}
