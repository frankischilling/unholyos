// Check when PrsExpression2 in Terry A. Davis's Compiler/PrsExp.HC
// records pending operators. Keep the line breaks after each operator.
U8 *op_line_code=
    "public I64 OLBody(reg RSI I64 a,reg RDI I64 b)\n"
    "{\n"
    "  a=a&15|\n"
    "    b;\n"
    "  a=a*3+\n"
    "    b;\n"
    "  a=a+b*3|\n"
    "    b;\n"
    "  a=(a&15)|\n"
    "    b;\n"
    "  a=a&~0x8000000000|\n"
    "    b;\n"
    "  a=a+b-\n"
    "    b;\n"
    "  a=a<b||\n"
    "    b;\n"
    "  a=a&1&&\n"
    "    b;\n"
    "  a=a<b<\n"
    "    10;\n"
    "  return a;\n"
    "}\n"
    "public I64 OLFrame(noreg I64 a,noreg I64 b)\n"
    "{\n"
    "  a=a&15|\n"
    "    b;\n"
    "  a=a*3+\n"
    "    b;\n"
    "  a=a+b*3|\n"
    "    b;\n"
    "  a=(a&15)|\n"
    "    b;\n"
    "  return a;\n"
    "}\n"
    "public I64 OLField(reg RSI I64 *a,reg RDI I64 b)\n"
    "{\n"
    "  *a=*a&15|\n"
    "    b;\n"
    "  *a=*a*3+\n"
    "    b;\n"
    "  *a=*a+b*3|\n"
    "    b;\n"
    "  *a=(*a&15)|\n"
    "    b;\n"
    "  return *a;\n"
    "}\n"
    "public I64 OLCond(I64 a,I64 b)\n"
    "{\n"
    "  I64 v=0;\n"
    "  if (a &&\n"
    "      b &&\n"
    "      a) v|=1;\n"
    "  if (a &&\n"
    "      !(b&1) &&\n"
    "      b) v|=2;\n"
    "  if (a &&\n"
    "      b&2 &&\n"
    "      a) v|=4;\n"
    "  if (a ||\n"
    "      b ||\n"
    "      a) v|=8;\n"
    "  return v;\n"
    "}\n"
    "public I64 OLWide(I64 a,I64 b)\n"
    "{\n"
    "  b+=a;\n"
    "  if (a==I64_MIN)\n"
    "    b=16;\n"
    "  return b;\n"
    "}\n";

I64 OLCheck(I64 mask)
{
  CHashSrcSym *sym;
  CDbgInfo *map;
  I64 i,bits=0,a=1,(*f)(I64 x,I64 y);
  if (!(sym=HashFind("OLBody",Fs->hash_table,mask))) return -1;
  f=HashVal(sym);
  if (f(1,2)!=1 || f(1,0)) return -2;
  map=sym->dbg_info;
  if (!map || map->min_line!=1 || map->max_line<21) return -3;
  for (i=3;i<=21;i++)
    if (map->body[i-1]) bits|=1<<i;
  if (!(sym=HashFind("OLFrame",Fs->hash_table,mask))) return -4;
  f=HashVal(sym);
  if (f(1,2)!=3) return -5;
  map=sym->dbg_info;
  if (!map || map->min_line!=23 || map->max_line<33) return -6;
  for (i=25;i<=33;i++)
    if (map->body[i-23]) bits|=1<<i;
  if (!(sym=HashFind("OLField",Fs->hash_table,mask))) return -7;
  f=HashVal(sym);
  if (f(&a,2)!=3 || a!=3) return -8;
  map=sym->dbg_info;
  if (!map || map->min_line!=35 || map->max_line<45) return -9;
  for (i=37;i<=45;i++)
    if (map->body[i-35]) bits|=1<<i;
  if (!(sym=HashFind("OLCond",Fs->hash_table,mask))) return -10;
  f=HashVal(sym);
  if (f(1,2)!=15 || f(0,0) || f(0,1)!=8) return -11;
  map=sym->dbg_info;
  if (!map || map->min_line!=47 || map->max_line<62) return -12;
  for (i=49;i<=62;i++)
    if (map->body[i-47]) bits|=1<<i;
  if (!(sym=HashFind("OLWide",Fs->hash_table,mask))) return -13;
  f=HashVal(sym);
  if (f(1,2)!=3 || f(I64_MIN,0)!=16) return -14;
  map=sym->dbg_info;
  if (!map || map->min_line!=64 || map->max_line<69 || !map->body[5]) return -15;
  for (i=66;i<=68;i++)
    if (map->body[i-64]) bits|=1<<(i-66);
  return bits;
}

U0 OperatorLineProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *prelude="",*project;
  if (!FileWrite("B:/OL.HC",op_line_code,StrLen(op_line_code))) return;
  ExeFile2("B:/OL.HC");
  jit=OLCheck(HTT_FUN);
  if (reference_headers) prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/OL.HC\"\n",prelude);
  Bool ok=FileWrite("B:/OL.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/OL.PRJ","B:/OL","B:/OL.BIN.Z") ||
      !Load("B:/OL.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/OL");
  "Operator lines %X %X DONE\n",jit,OLCheck(HTT_EXPORT_SYS_SYM);
}
