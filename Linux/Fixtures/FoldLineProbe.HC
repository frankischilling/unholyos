// Terry A. Davis's OptIC4 folds memory and register operands into the
// branch. Keep each condition, body and jump on a separate source line.
U8 *fold_line_code=
    "public I64 FoldPad(I64 x) {return x;}\n"
    "public I64 FoldBody(I64 noreg x,I64 noreg y,U8 b)\n"
    "{\n"
    "  I64 res=0;\n"
    "  if (x)\n"
    "    res+=1;\n"
    "  ;\n"
    "  if (!y)\n"
    "    res+=2;\n"
    "  ;\n"
    "  if (b)\n"
    "    res+=4;\n"
    "  ;\n"
    "  if (x&3)\n"
    "    res+=8;\n"
    "  ;\n"
    "  if (x<y)\n"
    "    res+=16;\n"
    "  ;\n"
    "  if (b<y)\n"
    "    res+=32;\n"
    "  ;\n"
    "  if (x<b)\n"
    "    res+=64;\n"
    "  ;\n"
    "  if (x==3)\n"
    "    res+=128;\n"
    "  ;\n"
    "  switch (x) {\n"
    "    case 3:\n"
    "      res+=256;\n"
    "      break;\n"
    "    default:\n"
    "      res+=512;\n"
    "      break;\n"
    "  }\n"
    "  return res;\n"
    "}\n"
    "public I64 FoldMask(U64 x)\n"
    "{\n"
    "  I64 bits=0;\n"
    "  if (x%1) bits|=1;\n"
    "  if (x%2) bits|=2;\n"
    "  if (x%4) bits|=4;\n"
    "  if (x%0x100000000) bits|=8;\n"
    "  if (x%0x200000000) bits|=16;\n"
    "  return bits;\n"
    "}\n"
    "public I64 FoldLogic(I64 noreg x,I64 noreg y)\n"
    "{\n"
    "  I64 res=0;\n"
    "  if (x\n"
    "      &&\n"
    "      y\n"
    "     )\n"
    "    res+=1;\n"
    "  ;\n"
    "  if (x\n"
    "      ||\n"
    "      !y\n"
    "     )\n"
    "    res+=2;\n"
    "  ;\n"
    "  return res;\n"
    "}\n"
    "_intern 0x6F I64 FoldRAX();\n"
    "public I64 FoldNarrow(I8 noreg x,I16 noreg y)\n"
    "{\n"
    "  if (x<y) return FoldRAX;\n"
    "  return 123;\n"
    "}\n"
    "public I64 FoldSplit(I64 noreg x,I64 noreg y)\n"
    "{\n"
    "  U8 *s=NULL;\n"
    "  if (x==3 &&\n"
    "      y!=4)\n"
    "    s=\"one\"\n"
    "      \"two\";\n"
    "  if (s) return s[3];\n"
    "  return 0;\n"
    "}\n";

I64 FoldLineCheck(I64 mask)
{
  CHashSrcSym *sym=HashFind("FoldBody",Fs->hash_table,mask);
  CDbgInfo *map;
  I64 (*body)(I64 x,I64 y,U8 b);
  I64 (*mod)(U64 x);
  I64 (*pair)(I64 x,I64 y);
  I64 i,bits=0;
  if (!sym || !(map=sym->dbg_info) || map->min_line!=2 ||
      map->max_line<37) return 0;
  for (i=5;i<=37;i++)
    if (map->body[i-map->min_line]) bits|=1<<(i-5);
  body=HashVal(sym);
  if (body && body(3,6,4)==509 && body(0,0,0)==514 &&
      body(4,1,0)==545) bits|=1<<33;
  if (!(sym=HashFind("FoldMask",Fs->hash_table,mask))) return bits;
  mod=HashVal(sym);
  if (mod && !mod(0) && mod(1)==30 && mod(2)==28 && mod(4)==24 &&
      mod(0x100000000)==16 && !mod(0x200000000) && mod(-1)==30)
    bits|=1<<34;
  if (!(sym=HashFind("FoldLogic",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->max_line-map->min_line<15) return bits;
  for (i=3;i<=15;i++)
    if (map->body[i]) bits|=1<<(i+32);
  pair=HashVal(sym);
  if (pair && pair(0,0)==2 && !pair(0,1) && pair(1,0)==2 && pair(1,1)==3)
    bits|=1<<48;
  if (!(sym=HashFind("FoldNarrow",Fs->hash_table,mask))) return bits;
  pair=HashVal(sym);
  if (pair && pair(-4,300)==300 && pair(-11,-9)==-9 && pair(7,1)==123)
    bits|=1<<49;
  if (!(sym=HashFind("FoldSplit",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->max_line-map->min_line<8) return bits;
  for (i=3;i<=8;i++)
    if (map->body[i]) bits|=1<<(i+47);
  pair=HashVal(sym);
  if (pair && pair(3,1)=='t' && !pair(3,4) && !pair(0,1))
    bits|=1<<56;
  return bits;
}

U0 FoldLineProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/FoldBody.HC",fold_line_code,StrLen(fold_line_code)))
    return;
  ExeFile2("B:/FoldBody.HC");
  jit=FoldLineCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/FoldBody.HC\"\n",prelude);
  Bool ok=FileWrite("B:/FoldLines.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/FoldLines.PRJ","B:/FoldLines","B:/FoldLines.BIN.Z") ||
      !Load("B:/FoldLines.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/FoldLines");
  aot=FoldLineCheck(HTT_EXPORT_SYS_SYM);
  "Fold lines %X %X DONE\n",jit,aot;
}
