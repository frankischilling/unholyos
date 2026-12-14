// Exercise the TEST operands selected by Terry A. Davis's ICAndBranch.
U8 *mask_branch_source=
    "I64 MaskRegs(I64 reg RSI x,I64 reg RDI y)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (x&y) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 MaskFrame(I64 noreg x,I64 noreg y)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (!(x&y)) return GetRAX+1;\n"
    "  return GetRAX;\n"
    "}\n"
    "I64 MaskByte(U8 noreg x,I64 reg RSI y)\n"
    "{\n"
    "  if (x&y) return GetRFlags&0x8C1;\n"
    "  return (GetRFlags&0x8C1)|0x1000;\n"
    "}\n"
    "I64 MaskWord(I64 reg RDI x,U16 noreg y)\n"
    "{\n"
    "  if (x&y) return GetRFlags&0x8C1;\n"
    "  return (GetRFlags&0x8C1)|0x1000;\n"
    "}\n"
    "U32 mask_global=0x80000000;\n"
    "I64 MaskDWord(I64 reg RSI x)\n"
    "{\n"
    "  if (mask_global&x) return GetRFlags&0x8C1;\n"
    "  return (GetRFlags&0x8C1)|0x1000;\n"
    "}\n"
    "I64 MaskWide(I64 noreg x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (x&0x100000003) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 MaskLeft(I64 reg RSI x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (0x100000003&x) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 MaskSigned(I8 noreg x,I64 noreg y)\n"
    "{\n"
    "  if (x&y) return GetRFlags&0x8C1;\n"
    "  return (GetRFlags&0x8C1)|0x1000;\n"
    "}\n"
    "I64 MaskIndex(U16 reg RSI *p,I64 reg RDI i,I64 noreg y)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (p[i]&y) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 MaskHigh(I64 noreg x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (x&-256) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 MaskUpdate(I64 noreg x,I64 noreg y)\n"
    "{\n"
    "  if (x++&y) return x;\n"
    "  return -x;\n"
    "}\n"
    "public I64 MaskChecks()\n"
    "{\n"
    "  I64 noreg bits=0;\n"
    "  U16 a[2];\n"
    "  a[0]=1; a[1]=3;\n"
    "  if (MaskRegs(3,2)==42) bits|=1;\n"
    "  if (MaskRegs(1,2)==43) bits|=2;\n"
    "  if (MaskFrame(3,2)==42) bits|=4;\n"
    "  if (MaskFrame(1,2)==43) bits|=8;\n"
    "  if (MaskByte(128,128)==0x80) bits|=16;\n"
    "  if (MaskWord(32768,32768)==0x80) bits|=32;\n"
    "  if (MaskDWord(0x80000000)==0x80) bits|=64;\n"
    "  if (MaskDWord(1)==0x1040) bits|=128;\n"
    "  if (MaskWide(0x100000000)==42) bits|=256;\n"
    "  if (MaskWide(4)==43) bits|=512;\n"
    "  if (MaskLeft(0x100000000)==42) bits|=1024;\n"
    "  if (MaskLeft(4)==43) bits|=2048;\n"
    "  if (MaskSigned(-128,128)==0x80) bits|=4096;\n"
    "  if (MaskSigned(-128,256)==0x1040) bits|=8192;\n"
    "  if (MaskIndex(a,1,2)==42) bits|=16384;\n"
    "  if (MaskIndex(a,0,2)==43) bits|=32768;\n"
    "  if (MaskHigh(-1)==42) bits|=65536;\n"
    "  if (MaskHigh(255)==43) bits|=131072;\n"
    "  if (MaskUpdate(3,2)==4) bits|=262144;\n"
    "  if (MaskUpdate(1,2)==-2) bits|=524288;\n"
    "  return bits;\n"
    "}\n";

I64 MaskResult(I64 kind)
{
  CHashSrcSym *sym=HashFind("MaskChecks",Fs->hash_table,kind);
  I64 (*f)();
  if (!sym || !(f=HashVal(sym))) return -1;
  return f();
}

U0 MaskBranchProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Mask.HC",mask_branch_source,StrLen(mask_branch_source))) return;
  ExeFile2("B:/Mask.HC");
  jit=MaskResult(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/Mask.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Mask.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Mask.PRJ","B:/Mask","B:/Mask.BIN.Z") ||
      !Load("B:/Mask.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Mask");
  "Mask branches %X %X DONE\n",jit,MaskResult(HTT_EXPORT_SYS_SYM);
}
