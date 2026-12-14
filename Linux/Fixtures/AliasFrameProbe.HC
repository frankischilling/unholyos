// Frame address and typecast patterns from Terry A. Davis's PrsVarInit,
// StrPrintJoin, ICAddSubEctEqu and Date2Struct.
U8 *alias_frame_source=
    "public I64 SlotUnsigned(I64 noreg n)\n"
    "{\n"
    "  I64 slot=0x8000000000000000,keep=n*2;\n"
    "  slot(U64)>>=1;\n"
    "  if (slot!=0x4000000000000000) return -1;\n"
    "  return keep+n+3;\n"
    "}\n"
    "I64 AliasSum(F64 a,I64 b) {return ToI64(a)+b;}\n"
    "public I64 SlotFloat(I64 noreg n)\n"
    "{\n"
    "  I64 slot,keep=n*2;\n"
    "  slot(F64)=ToF64(n);\n"
    "  if (n==13 && slot!=0x402A000000000000) return -1;\n"
    "  if (slot(F64)++!=n || slot(F64)!=n+1) return -1;\n"
    "  if (--slot(F64)!=n) return -1;\n"
    "  slot(F64)+=0.5;\n"
    "  if (AliasSum(slot(F64),slot(F64))!=2*ToI64(n+0.5)) return -1;\n"
    "  slot(F64)-=0.5;\n"
    "  if (slot(F64)!=n) return -1;\n"
    "  SetRAX(n);\n"
    "  slot(F64)=GetRAX;\n"
    "  return keep+ToI64(slot(F64))+3;\n"
    "}\n"
    "public I64 SlotPtr(I64 noreg n)\n"
    "{\n"
    "  I64 slot=n,*p,keep=n*2;\n"
    "  p=&slot;\n"
    "  *p+=3;\n"
    "  return keep+slot;\n"
    "}\n"
    "public I64 SlotQuotient(I64 noreg n)\n"
    "{\n"
    "  U64 slot=10*(n+3)+7;\n"
    "  I64 keep=n*2;\n"
    "  if (ModU64(&slot,10)!=7) return -1;\n"
    "  return keep+slot;\n"
    "}\n"
    "public I64 SlotLength(I64 noreg n)\n"
    "{\n"
    "  U8 slot[4];\n"
    "  I64 keep=n*2;\n"
    "  slot[0]='a';slot[1]='b';slot[2]='c';slot[3]=0;\n"
    "  return keep+n+StrLen(slot);\n"
    "}\n"
    "public I64 SlotFloatAddr(I64 noreg n)\n"
    "{\n"
    "  I64 slot,keep=n*2,copy;\n"
    "  slot(F64)=ToF64(n);\n"
    "  MemCpy(&copy,&slot,8);\n"
    "  return keep+ToI64(copy(F64))+3;\n"
    "}\n";

I64 AliasCheck(U8 *name,I64 kind)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  CHashFun *fun;
  CMemberLst *slot,*keep;
  I64 (*f)(I64 n);
  I64 bits=0;
  if (!sym || !(f=HashVal(sym))) return 0;
  if (f(13)==42 && !f(-1)) bits|=1;
  if (kind==HTT_FUN) {
    fun=sym;
    slot=MemberFind("slot",fun);
    keep=MemberFind("keep",fun);
    if (slot) {
      if (slot->reg<0 || slot->reg>=16) bits|=2;
      else if (fun->used_reg_mask&(1<<slot->reg)) bits|=8;
    }
    if (keep && keep->reg>=0 && keep->reg<16 &&
        fun->used_reg_mask&(1<<keep->reg)) bits|=4;
  }
  return bits;
}

I64 AliasChecks(I64 kind)
{
  return AliasCheck("SlotUnsigned",kind) | AliasCheck("SlotFloat",kind)<<4 |
         AliasCheck("SlotPtr",kind)<<8 | AliasCheck("SlotQuotient",kind)<<12 |
         AliasCheck("SlotLength",kind)<<16 | AliasCheck("SlotFloatAddr",kind)<<20;
}

U0 AliasFrameProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Aliases.HC",alias_frame_source,StrLen(alias_frame_source))) return;
  ExeFile2("B:/Aliases.HC");
  jit=AliasChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/Aliases.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Aliases.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Aliases.PRJ","B:/Aliases","B:/Aliases.BIN.Z") ||
      !Load("B:/Aliases.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Aliases");
  "Frame aliases %X %X DONE\n",jit,AliasChecks(HTT_EXPORT_SYS_SYM);
}
