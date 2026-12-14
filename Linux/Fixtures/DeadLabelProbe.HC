// Exercise label use counts from Terry A. Davis's Compiler/PrsStmt.HC,
// Compiler/OptPass3.HC and Compiler/OptPass4.HC.
U8 *dl_code=
    "public I64 DLReturn(I64 n)\n"
    "{\n"
    "  if (n)\n"
    "    return 1;\n"
    "  else\n"
    "    return 2;\n"
    "  n+=30;\n"
    "  return n;\n"
    "}\n"
    "public I64 DLUnused(I64 n)\n"
    "{\n"
    "  goto dl_exit;\n"
    "dl_unused:\n"
    "  n+=10;\n"
    "  n+=20;\n"
    "dl_exit:\n"
    "  return n;\n"
    "}\n"
    "public I64 DLLoop(I64 n)\n"
    "{\n"
    "  do {\n"
    "    return n+1;\n"
    "  } while (--n);\n"
    "  return 42;\n"
    "}\n"
    "public I64 DLCases(I64 n)\n"
    "{\n"
    "  switch (n) {\n"
    "    case 1:\n"
    "      return 11;\n"
    "    case 2:\n"
    "      n+=20;\n"
    "      break;\n"
    "    default:\n"
    "      n+=30;\n"
    "  }\n"
    "  return n;\n"
    "}\n"
    "public I64 DLAsm(I64 n)\n"
    "{\n"
    "  asm {\n"
    "    JMP dl_in\n"
    "  }\n"
    "  return 0;\n"
    "dl_in:\n"
    "  return n+2;\n"
    "}\n"
    "public I64 DLCatch(I64 n)\n"
    "{\n"
    "  try {\n"
    "    if (n) throw('DL');\n"
    "    n=3;\n"
    "  } catch {\n"
    "    Fs->catch_except=TRUE;\n"
    "    n=4;\n"
    "  }\n"
    "  return n;\n"
    "}\n"
    "public I64 DLEmpty(I64 n)\n"
    "{\n"
    "  I64 sum=0;\n"
    "  switch (n) {\n"
    "    case 1:\n"
    "      sum+=n;\n"
    "      break;\n"
    "    case 2:\n"
    "      break;\n"
    "    case 3:\n"
    "      break;\n"
    "    default:\n"
    "      sum=4;\n"
    "  }\n"
    "  return sum;\n"
    "}\n";

I64 DLCheck(I64 mask)
{
  I64 i,bits=0,(*f)(I64 n);
  CHashSrcSym *sym;
  CDbgInfo *map;
  if (!(sym=HashFind("DLReturn",Fs->hash_table,mask))) return -1;
  f=HashVal(sym);
  if (f(1)!=1 || f(0)!=2) return -2;
  map=sym->dbg_info;
  if (!map || map->min_line!=1 || map->max_line<8) return -3;
  for (i=3;i<=8;i++)
    if (map->body[i-1]) bits|=1<<i;
  if (!(sym=HashFind("DLUnused",Fs->hash_table,mask))) return -4;
  f=HashVal(sym);
  if (f(5)!=5) return -5;
  map=sym->dbg_info;
  if (!map || map->min_line!=10 || map->max_line<17) return -6;
  for (i=12;i<=17;i++)
    if (map->body[i-10]) bits|=1<<i;
  if (!(sym=HashFind("DLLoop",Fs->hash_table,mask))) return -7;
  f=HashVal(sym);
  if (f(7)!=8) return -8;
  map=sym->dbg_info;
  if (!map || map->min_line!=19 || map->max_line<24) return -9;
  for (i=21;i<=24;i++)
    if (map->body[i-19]) bits|=1<<i;
  if (!(sym=HashFind("DLCases",Fs->hash_table,mask))) return -10;
  f=HashVal(sym);
  if (f(1)!=11 || f(2)!=22 || f(3)!=33) return -11;
  map=sym->dbg_info;
  if (!map || map->min_line!=26 || map->max_line<37) return -12;
  for (i=28;i<=37;i++)
    if (map->body[i-26]) bits|=1<<i;
  if (!(sym=HashFind("DLAsm",Fs->hash_table,mask))) return -13;
  f=HashVal(sym);
  if (f(3)!=5) return -14;
  if (!(sym=HashFind("DLCatch",Fs->hash_table,mask))) return -15;
  f=HashVal(sym);
  if (f(0)!=3 || f(1)!=4) return -16;
  if (!(sym=HashFind("DLEmpty",Fs->hash_table,mask))) return -17;
  f=HashVal(sym);
  if (f(1)!=1 || f(2) || f(3) || f(4)!=4) return -18;
  map=sym->dbg_info;
  if (!map || map->min_line!=59 || map->max_line<73) return -19;
  for (i=61;i<=73;i++)
    if (map->body[i-59]) bits|=1<<(i-20);
  return bits;
}

U0 DeadLabelProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *prelude="",*project;
  if (!FileWrite("B:/DL.HC",dl_code,StrLen(dl_code))) return;
  ExeFile2("B:/DL.HC");
  jit=DLCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "_intern IC_FS CTask *Fs();\n"
            "import U0 SysTry(U8 *,U8 *);import U0 SysUntry();\n"
            "import U0 throw(I64 ch=0,Bool no_log=FALSE);\n";
  project=MStrPrint("%s#include \"B:/DL.HC\"\n",prelude);
  Bool ok=FileWrite("B:/DL.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/DL.PRJ","B:/DL","B:/DL.BIN.Z") ||
      !Load("B:/DL.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/DL");
  "Dead labels %X %X DONE\n",jit,DLCheck(HTT_EXPORT_SYS_SYM);
}
