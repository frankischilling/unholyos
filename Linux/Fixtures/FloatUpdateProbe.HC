// Exercise Terry A. Davis's ICFOpEqu in both the JIT and loaded modules.
// Split the operation over two lines to check the debug map as well.
U8 *fu_code=
    "public I64 FUPad(I64 n) {return n;}\n"
    "public I64 FUDisp(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]+=\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUIndex(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[i]-=\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUAlias(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]*=\n"
    "       p[2];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUPool(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]/=\n"
    "       2.5;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUOne(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]-=\n"
    "       1.0;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUPtr(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  *p+=\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUZero(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[0]/=\n"
    "       2.0;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUSrc(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R15 y=p[1]; SetRAX(42);\n"
    "  p[2]*=\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUDst(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R14 x=p[2]; I64 reg R10 a; SetRAX(42);\n"
    "  x-=\n"
    "       p[1];\n"
    "  a=GetRAX; p[2]=x; return a;\n"
    "}\n"
    "public I64 FUPair(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R14 x=p[2]; F64 reg R15 y=p[1]; I64 reg R10 a; SetRAX(42);\n"
    "  x/=\n"
    "       y;\n"
    "  a=GetRAX; p[2]=x; return a;\n"
    "}\n"
    "public I64 FUSame(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R14 x=p[2]; I64 reg R10 a; SetRAX(42);\n"
    "  x+=\n"
    "       x;\n"
    "  a=GetRAX; p[2]=x; return a;\n"
    "}\n"
    "public F64 FULive(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  return p[2]+=\n"
    "       p[1];\n"
    "}\n"
    "public F64 FULivePtr(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  return *p-=\n"
    "       p[1];\n"
    "}\n"
    "public F64 FULivePair(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R14 x=p[2]; F64 reg R15 y=p[1]; F64 reg R10 a; SetRAX(42);\n"
    "  a=x*=\n"
    "       y;\n"
    "  p[2]=x; return a;\n"
    "}\n"
    "public I64 FUFrame(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 noreg x=p[2]; I64 reg R10 a; SetRAX(42);\n"
    "  x/=\n"
    "       p[1];\n"
    "  a=GetRAX; p[2]=x; return a;\n"
    "}\n"
    "F64 fu_value;\n"
    "public I64 FUGlobal(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  I64 reg R10 a; fu_value=p[2]; SetRAX(42);\n"
    "  fu_value-=\n"
    "       p[1];\n"
    "  a=GetRAX; p[2]=fu_value; return a;\n"
    "}\n"
    "public I64 FUMulAdd(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]+=\n"
    "       p[0]*p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FURegChain(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R14 x=p[2]; I64 reg R10 a; SetRAX(42);\n"
    "  x-=\n"
    "       p[0]/p[1];\n"
    "  a=GetRAX; p[2]=x; return a;\n"
    "}\n"
    "public I64 FUExtended(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  p[2]=-2.0; SetRAX(42);\n"
    "  p[2]+=\n"
    "       p[1]+0x3CA0000000000000(F64);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FURegIndex(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R15 y=p[1]; SetRAX(42);\n"
    "  p[i]/=\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUInteger(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]*=\n"
    "       2;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUPtrFrame(F64 noreg *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  *p-=\n"
    "       1.0;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUPtrReg(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 reg R15 y=p[1]; SetRAX(42);\n"
    "  *p/=\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FUFrameSrc(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  F64 noreg y=p[1]; SetRAX(42);\n"
    "  p[2]-=\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n";

// Each digit records the two source lines, the accumulator and all four cells.
I64 FUCase(U8 *name,I64 kind,F64 expected,I64 slot=2,Bool live=FALSE)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  I64 (*f)(F64 *p,I64 i),bits=0,r;
  F64 a[4];
  CDbgInfo *map;
  if (!sym || !(map=sym->dbg_info) || map->max_line-map->min_line<4) return 0;
  if (map->body[3]) bits|=1;
  if (map->body[4]) bits|=2;
  a[0]=7.0; a[1]=2.0; a[2]=8.0; a[3]=3.0;
  f=HashVal(sym);
  r=f(a,2);
  if (live && r==expected(I64) || !live && r==42) bits|=4;
  if (a[slot](I64)==expected(I64) && a[1]==2.0 && a[3]==3.0 &&
      (slot==2 && a[0]==7.0 || !slot && a[2]==8.0)) bits|=8;
  return bits;
}

I64 FUResult(I64 kind)
{
  return FUCase("FUDisp",kind,10.0)|
         FUCase("FUIndex",kind,6.0)<<4|
         FUCase("FUAlias",kind,64.0)<<8|
         FUCase("FUPool",kind,3.2)<<12|
         FUCase("FUOne",kind,7.0)<<16|
         FUCase("FUPtr",kind,9.0,0)<<20|
         FUCase("FUZero",kind,3.5,0)<<24|
         FUCase("FUSrc",kind,16.0)<<28|
         FUCase("FUDst",kind,6.0)<<32|
         FUCase("FUPair",kind,4.0)<<36|
         FUCase("FUSame",kind,16.0)<<40|
         FUCase("FULive",kind,10.0,2,TRUE)<<44|
         FUCase("FULivePtr",kind,5.0,0)<<48|
         FUCase("FULivePair",kind,16.0,2,TRUE)<<52|
         FUCase("FUFrame",kind,4.0)<<56|
         FUCase("FUGlobal",kind,6.0)<<60;
}

I64 FUMore(I64 kind)
{
  return FUCase("FUMulAdd",kind,22.0)|
         FUCase("FURegChain",kind,4.5)<<4|
         FUCase("FUExtended",kind,0x3CA0000000000000(F64))<<8|
         FUCase("FURegIndex",kind,4.0)<<12|
         FUCase("FUInteger",kind,16.0)<<16|
         FUCase("FUPtrFrame",kind,6.0,0)<<20|
         FUCase("FUPtrReg",kind,3.5,0)<<24|
         FUCase("FUFrameSrc",kind,6.0)<<28;
}

U0 FloatUpdateProbe(Bool reference_headers=FALSE)
{
  I64 jit,more;
  U8 *project,*prelude="";
  if (!FileWrite("B:/FU.HC",fu_code,StrLen(fu_code))) return;
  ExeFile2("B:/FU.HC");
  jit=FUResult(HTT_FUN);
  more=FUMore(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/FU.HC\"\n",prelude);
  Bool ok=FileWrite("B:/FU.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/FU.PRJ","B:/FU","B:/FU.BIN.Z") ||
      !Load("B:/FU.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/FU");
  "Float updates %X %X\n",jit,FUResult(HTT_EXPORT_SYS_SYM);
  "Float chains %X %X DONE\n",more,FUMore(HTT_EXPORT_SYS_SYM);
}
