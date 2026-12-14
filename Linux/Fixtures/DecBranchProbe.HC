// Terry A. Davis's OptBrZero and OptBrNotZero fold --n into a flag
// branch. Check both paths and keep the postfix operation separate.
U8 *dec_branch_source=
    "public I64 DecPad(I64 n) {return n;}\n"
    "public I64 DecReg(I64 reg R12 n)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (--n)\n"
    "    return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 DecFrame(I64 noreg n)\n"
    "{\n"
    "  SetRAX(56);\n"
    "  if (! --n) return GetRAX+1;\n"
    "  return GetRAX;\n"
    "}\n"
    "I64 DecByte(U8 reg RSI *p,I64 reg R10 i)\n"
    "{\n"
    "  SetRAX(67);\n"
    "  if (--p[i]) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 DecFlags(I16 reg RDI *p)\n"
    "{\n"
    "  if (--p[1]) return GetRFlags&0x8C0;\n"
    "  return (GetRFlags&0x8C0)|0x1000;\n"
    "}\n"
    "I64 DecPtr(I64 noreg *p)\n"
    "{\n"
    "  SetRAX(79);\n"
    "  if (--p) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "I64 DecLoop(I64 reg RSI n)\n"
    "{\n"
    "  SetRAX(93);\n"
    "  do ; while (--n);\n"
    "  return GetRAX;\n"
    "}\n"
    "I64 DecPost(I64 reg RSI n)\n"
    "{\n"
    "  if (n--) return n+7;\n"
    "  return n;\n"
    "}\n"
    "public I64 DecChecks()\n"
    "{\n"
    "  U8 p[4];\n"
    "  I16 w[2];\n"
    "  I64 flags,bits=0;\n"
    "  p[0]=3; p[1]=1; p[2]=0; p[3]=7;\n"
    "  if (DecReg(2)==42) bits|=1;\n"
    "  if (DecReg(1)==43) bits|=2;\n"
    "  if (DecFrame(1)==57) bits|=4;\n"
    "  if (DecFrame(2)==56) bits|=8;\n"
    "  if (DecByte(p,1)==68 && !p[1]) bits|=16;\n"
    "  if (DecByte(p,2)==67 && p[2]==255 && p[0]==3 && p[3]==7) bits|=32;\n"
    "  w[1]=-32768; flags=DecFlags(w);\n"
    "  if (flags==0x800 && w[1]==32767) bits|=64;\n"
    "  w[1]=1; flags=DecFlags(w);\n"
    "  if (flags==0x1040 && !w[1]) bits|=128;\n"
    "  if (DecPtr(8)==80) bits|=256;\n"
    "  if (DecPtr(16)==79) bits|=512;\n"
    "  if (DecLoop(7)==93) bits|=1024;\n"
    "  if (DecPost(1)==7 && DecPost(0)==-1) bits|=2048;\n"
    "  return bits;\n"
    "}\n";

I64 DecResult(I64 kind)
{
  CHashSrcSym *sym=HashFind("DecChecks",Fs->hash_table,kind);
  I64 (*f)();
  CDbgInfo *map;
  I64 bits;
  if (!sym || !(f=HashVal(sym))) return -1;
  bits=f();
  if (!(sym=HashFind("DecReg",Fs->hash_table,kind))) return -1;
  map=sym->dbg_info;
  if (!map || map->min_line!=2 || map->max_line<7) return -1;
  if (!map->body[3] && map->body[4] && map->body[5]) bits|=4096;
  return bits;
}

U0 DecBranchProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Dec.HC",dec_branch_source,StrLen(dec_branch_source))) return;
  ExeFile2("B:/Dec.HC");
  jit=DecResult(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/Dec.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Dec.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Dec.PRJ","B:/Dec","B:/Dec.BIN.Z") ||
      !Load("B:/Dec.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Dec");
  "Decrement branches %X %X DONE\n",jit,DecResult(HTT_EXPORT_SYS_SYM);
}
