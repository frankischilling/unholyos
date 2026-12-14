// Compare the labels and dead code in Terry A. Davis's OptPass012.HC
// and OptPass4.HC. Keep the dead expressions on their own lines.
U8 *flow_code=
    "public I64 FLBody(I64 n)\n"
    "{\n"
    "  I64 sum=0;\n"
    "  if (!n) goto finish;\n"
    "  goto first;\n"
    "  sum+=100;\n"
    "first:\n"
    "  goto second;\n"
    "  sum+=200;\n"
    "second:\n"
    "  sum+=n;\n"
    "  if (--n) goto first;\n"
    "finish:\n"
    "  return sum;\n"
    "  sum+=400;\n"
    "}\n"
    "public I64 FLLoop(I64 n)\n"
    "{\n"
    "  I64 sum=0;\n"
    "  while (n) {\n"
    "    if (n<0) break;\n"
    "    sum+=n--;\n"
    "  }\n"
    "  return sum;\n"
    "}\n"
    "public I64 FLCase(I64 n)\n"
    "{\n"
    "  I64 sum=0;\n"
    "  switch (n) {\n"
    "    case 0:\n"
    "      sum=1;\n"
    "      break;\n"
    "      sum=2;\n"
    "    case 1:\n"
    "    case 2:\n"
    "      sum=3;\n"
    "      break;\n"
    "    default:\n"
    "      sum=4;\n"
    "      break;\n"
    "  }\n"
    "  return sum;\n"
    "}\n"
    "public I64 FLNested(I64 n)\n"
    "{\n"
    "  I64 sum=0;\n"
    "  if (n) {\n"
    "    switch (n) {\n"
    "      case 1:\n"
    "        sum=2;\n"
    "        break;\n"
    "      default:\n"
    "        sum=3;\n"
    "        break;\n"
    "    }\n"
    "  } else\n"
    "    sum=4;\n"
    "  return sum;\n"
    "}\n";

I64 FLCheck(I64 mask)
{
  CHashSrcSym *sym;
  CDbgInfo *map;
  I64 i,bits=0,(*f)(I64 n);
  if (!(sym=HashFind("FLBody",Fs->hash_table,mask))) return -1;
  f=HashVal(sym);
  if (f(0) || f(4)!=10) return -2;
  map=sym->dbg_info;
  if (!map || map->min_line!=1 || map->max_line<15) return -3;
  for (i=3;i<=15;i++)
    if (map->body[i-1]) bits|=1<<i;
  if (!(sym=HashFind("FLLoop",Fs->hash_table,mask))) return -4;
  f=HashVal(sym);
  if (f(-1) || f(0) || f(3)!=6) return -5;
  map=sym->dbg_info;
  if (!map || map->min_line!=17 || map->max_line<24) return -6;
  for (i=19;i<=24;i++)
    if (map->body[i-17]) bits|=1<<i;
  if (!(sym=HashFind("FLCase",Fs->hash_table,mask))) return -7;
  f=HashVal(sym);
  if (f(0)!=1 || f(1)!=3 || f(2)!=3 || f(3)!=4) return -8;
  map=sym->dbg_info;
  if (!map || map->min_line!=26 || map->max_line<42) return -9;
  for (i=28;i<=42;i++)
    if (map->body[i-26]) bits|=1<<i;
  if (!(sym=HashFind("FLNested",Fs->hash_table,mask))) return -10;
  f=HashVal(sym);
  if (f(0)!=4 || f(1)!=2 || f(2)!=3) return -11;
  map=sym->dbg_info;
  if (!map || map->min_line!=44 || map->max_line<58) return -12;
  for (i=46;i<=58;i++)
    if (map->body[i-44]) bits|=1<<i;
  return bits;
}

U0 LabelFlowProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *prelude="",*project;
  if (!FileWrite("B:/FL.HC",flow_code,StrLen(flow_code))) return;
  ExeFile2("B:/FL.HC");
  jit=FLCheck(HTT_FUN);
  if (reference_headers) prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/FL.HC\"\n",prelude);
  Bool ok=FileWrite("B:/FL.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/FL.PRJ","B:/FL","B:/FL.BIN.Z") ||
      !Load("B:/FL.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/FL");
  "Label flow %X %X DONE\n",jit,FLCheck(HTT_EXPORT_SYS_SYM);
}
