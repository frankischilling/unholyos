// Terry A. Davis's OptPass6 can give ICFOp the assignment destination.
// Compare debugger lines and the accumulator after each store.
U8 *fs_code=
    "public I64 FSPad(I64 n) {return n;}\n"
    "public I64 FSAdd(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]+\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSSub(F64 reg RDI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]-\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSMul(F64 reg R10 *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]*\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSDiv(F64 reg R14 *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]/\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSMod(F64 reg R15 *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]%\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSNonPtr(F64 reg R13 *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]-\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSIndex(F64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[i]=p[0]+\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSFrame(F64 reg RSI *p)\n"
    "{\n"
    "  F64 noreg v; I64 reg R14 r; SetRAX(42);\n"
    "  v=p[0]*\n"
    "    p[1];\n"
    "  r=GetRAX; p[2]=v; return r;\n"
    "}\n"
    "public I64 FSReg(F64 reg RSI *p)\n"
    "{\n"
    "  F64 reg R11 v; I64 reg R14 r; SetRAX(42);\n"
    "  v=p[0]/\n"
    "    p[1];\n"
    "  r=GetRAX; p[2]=v; return r;\n"
    "}\n"
    "public I64 FSFields(I64 reg RSI *p,I64 reg RDI *q,I64 reg R10 *s)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2](F64)=q[0](F64)+\n"
    "            s[1](F64);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSPair(F64 reg RSI *p)\n"
    "{\n"
    "  F64 reg R10 x=p[0]; F64 reg R11 y=p[1]; SetRAX(42);\n"
    "  p[2]=x-\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSRight(F64 reg RSI *p)\n"
    "{\n"
    "  F64 reg R12 y=p[1]; SetRAX(42);\n"
    "  p[2]=p[0]/\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSLeft(F64 reg RSI *p)\n"
    "{\n"
    "  F64 reg R14 x=p[0]; SetRAX(42);\n"
    "  p[2]=x+\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSAlias(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[2]*\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSLiteral(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]-\n"
    "       2.5;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSReverse(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=1.0/\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSOne(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[0]-\n"
    "       1.0;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSReverseSub(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=2.5-\n"
    "       p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSZero(F64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[2]*\n"
    "       0.0;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 FSRegMod(F64 reg RSI *p)\n"
    "{\n"
    "  F64 reg R14 x=p[0]; F64 reg R15 y=p[1]; SetRAX(42);\n"
    "  p[2]=x%\n"
    "       y;\n"
    "  return GetRAX;\n"
    "}\n";

I64 FSCase(U8 *name,I64 kind,F64 expected,I64 args=1)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  I64 (*f)(F64 *p),(*g)(F64 *p,I64 i),(*h)(F64 *p,F64 *q,F64 *s);
  F64 a[4];
  I64 bits=0,r;
  CDbgInfo *map;
  if (!sym || !(map=sym->dbg_info) || map->max_line-map->min_line<4) return -1;
  if (map->body[3]) bits|=1;
  if (map->body[4]) bits|=2;
  a[0]=7.0; a[1]=2.0; a[2]=-1.0; a[3]=3.0;
  if (args==1) {
    f=HashVal(sym); r=f(a);
  } else if (args==2) {
    g=HashVal(sym); r=g(a,2);
  } else {
    h=HashVal(sym); r=h(a,a,a);
  }
  if (r==42) bits|=4;
  if (r==expected(I64)) bits|=8;
  if (a[2]==expected) bits|=16;
  if (a[0]==7.0 && a[1]==2.0 && a[3]==3.0) bits|=32;
  return bits;
}

I64 FSResult(I64 kind)
{
  return FSCase("FSAdd",kind,9.0)|FSCase("FSSub",kind,5.0)<<6|
         FSCase("FSMul",kind,14.0)<<12|FSCase("FSDiv",kind,3.5)<<18|
         FSCase("FSMod",kind,1.0)<<24|FSCase("FSNonPtr",kind,5.0)<<30|
         FSCase("FSIndex",kind,9.0,2)<<36|FSCase("FSFrame",kind,14.0)<<42|
         FSCase("FSReg",kind,3.5)<<48|FSCase("FSFields",kind,9.0,3)<<54;
}

I64 FSMore(I64 kind)
{
  I64 sign=I64_MIN;
  return FSCase("FSPair",kind,5.0)|FSCase("FSRight",kind,3.5)<<6|
         FSCase("FSLeft",kind,9.0)<<12|FSCase("FSAlias",kind,-2.0)<<18|
         FSCase("FSLiteral",kind,4.5)<<24|FSCase("FSReverse",kind,0.5)<<30|
         FSCase("FSOne",kind,6.0)<<36|FSCase("FSReverseSub",kind,0.5)<<42|
         FSCase("FSZero",kind,sign(F64))<<48|FSCase("FSRegMod",kind,1.0)<<54;
}

U0 FloatStoreProbe(Bool reference_headers=FALSE)
{
  I64 jit,more;
  U8 *project,*prelude="";
  if (!FileWrite("B:/FS.HC",fs_code,StrLen(fs_code))) return;
  ExeFile2("B:/FS.HC");
  jit=FSResult(HTT_FUN);
  more=FSMore(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/FS.HC\"\n",prelude);
  Bool ok=FileWrite("B:/FS.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/FS.PRJ","B:/FS","B:/FS.BIN.Z") ||
      !Load("B:/FS.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/FS");
  "Float stores %X %X\n",jit,FSResult(HTT_EXPORT_SYS_SYM);
  "Float operands %X %X DONE\n",more,FSMore(HTT_EXPORT_SYS_SYM);
}
