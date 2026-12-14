// Terry A. Davis's OptPass5 folds a direct left operand into the operator.
// LOChange writes the same cell before the operator reads it.
U8 *left_operand_code=
    "public I64 LOChange(I64 *p) {p[1]=12;return 3;}\n"
    "public I64 LOCheck(I64 reg RSI *p,I64 reg R12 i,I64 reg R13 x,I64 noreg y)\n"
    "{\n"
    "  I64 bits=0;\n"
    "  p[1]=5; if (p[1]+LOChange(p)==15) bits|=1;\n"
    "  p[1]=5; if (p[1]-LOChange(p)==9) bits|=2;\n"
    "  p[1]=5; if ((p[1]|LOChange(p))==15) bits|=4;\n"
    "  p[1]=5; if ((p[1]^LOChange(p))==15) bits|=8;\n"
    "  p[1]=5; if (!(p[1]&LOChange(p))) bits|=16;\n"
    "  p[1]=5; if (p[i]+LOChange(p)==15) bits|=32;\n"
    "  p[1]=5; if (p[i]-LOChange(p)==9) bits|=64;\n"
    "  if (x+(x=12)==24) bits|=128;\n"
    "  if (y+(y=12)==24) bits|=256;\n"
    "  if (x-(x=3)==0) bits|=512;\n"
    "  if (y-(y=3)==0) bits|=1024;\n"
    "  p[1]=5; if (p[1]*LOChange(p)==36) bits|=2048;\n"
    "  p[1]=5; if (p[1]/LOChange(p)==4) bits|=4096;\n"
    "  p[1]=5; if (!(p[1]%LOChange(p))) bits|=8192;\n"
    "  p[1]=5; if (p[1]<<LOChange(p)==96) bits|=16384;\n"
    "  p[1]=5; if (p[1]>>LOChange(p)==1) bits|=32768;\n"
    "  p[1]=5; if (p[1]==LOChange(p)*4) bits|=65536;\n"
    "  p[1]=5; if (p[1]>LOChange(p)*2) bits|=131072;\n"
    "  p[1]=5; if (p[1](U8)+LOChange(p)==15) bits|=262144;\n"
    "  return bits;\n"
    "}\n"
    "public I64 LOMask(I64 reg RSI *p,I64 reg R12 x)\n"
    "{\n"
    "  p[1]=p[1]&\n"
    "        ~0x8000000000|x&0x8000000000;\n"
    "  return p[1];\n"
    "}\n";

I64 LOResult(I64 kind)
{
  CHashSrcSym *sym;
  I64 (*f)(I64 *p,I64 i,I64 x,I64 y),(*m)(I64 *p,I64 x);
  I64 p[3],bits;
  CDbgInfo *map;
  if (!(sym=HashFind("LOCheck",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  bits=f(p,1,5,5);
  if (!(sym=HashFind("LOMask",Fs->hash_table,kind))) return -1;
  m=HashVal(sym);
  p[1]=99;
  if (m(p,0x8000000000)==0x8000000063 && m(p,0)==99) bits|=524288;
  map=sym->dbg_info;
  if (map && map->min_line<=28 && map->max_line>=29 &&
      !map->body[28-map->min_line] && map->body[29-map->min_line]) bits|=1048576;
  return bits;
}

U0 LeftOperandProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/LO.HC",left_operand_code,StrLen(left_operand_code))) return;
  ExeFile2("B:/LO.HC");
  jit=LOResult(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/LO.HC\"\n",prelude);
  Bool ok=FileWrite("B:/LO.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/LO.PRJ","B:/LO","B:/LO.BIN.Z") ||
      !Load("B:/LO.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/LO");
  "Left operands %X %X DONE\n",jit,LOResult(HTT_EXPORT_SYS_SYM);
}
