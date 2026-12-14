// Terry A. Davis's PrsAsmBlk groups adjacent bare instructions. Keep
// comments and blank lines here to distinguish the lexer's two lines.
U8 *inline_map_src=
    "public I64 InlinePad(I64 x) {return x;}\n"
    "_intern 0x7C Bool InlineClear(I64 *p,I64 bit);\n"
    "public I64 InlineBody(I64 noreg x)\n"
    "{\n"
    "  I64 n=1;\n"
    "  asm {\n"
    "    NOP\n"
    "    NOP // block end\n"
    "  };\n"
    "  x++;\n"
    "  NOP\n"
    "  NOP // bare end\n"
    "\n"
    "  x++;\n"
    "  while (InlineClear(&n,0))\n"
    "    PAUSE\n"
    "\n"
    "  x++;\n"
    "  asm {\n"
    "    NOP\n"
    "    NOP\n"
    "  };\n"
    "  NOP // single instruction\n"
    "  return x+n;\n"
    "}\n"
    "_intern 0x6D I64 InlineCarry();\n"
    "_intern 0x6F I64 InlineRAX();\n"
    "_intern 0x77 Bool InlineBit(U8 *p,I64 bit);\n"
    "public I64 InlineFlags(U8 noreg *p,I64 noreg bit)\n"
    "{\n"
    "  MOV RAX,42\n"
    "  STC\n"
    "  if (!InlineCarry) return -1;\n"
    "  CLC\n"
    "  if (InlineCarry) return -2;\n"
    "  if (InlineBit(p,7)) return InlineRAX;\n"
    "  if (InlineBit(p,8)) return InlineRAX;\n"
    "  if (InlineBit(p,63)) return InlineRAX;\n"
    "  if (InlineBit(p,bit)) return InlineRAX;\n"
    "  if (InlineBit(p,64)) return InlineRAX;\n"
    "  if (InlineBit(p,-1)) return -3;\n"
    "  return 0;\n"
    "}\n";

I64 InlineMapCheck(I64 mask)
{
  CHashSrcSym *sym=HashFind("InlineBody",Fs->hash_table,mask);
  CDbgInfo *map;
  I64 (*body)(I64 x);
  I64 (*flags)(U8 *p,I64 bit);
  I64 i,bits=0,words[3];
  I64 *p=&words[1];
  if (!sym || !(map=sym->dbg_info) || map->min_line!=3 ||
      map->max_line<24) return 0;
  for (i=5;i<=24;i++)
    if (map->body[i-map->min_line]) bits|=1<<(i-5);
  body=HashVal(sym);
  if (body && body(39)==42 && body(-3)==0) bits|=1<<20;
  if (!(sym=HashFind("InlineFlags",Fs->hash_table,mask))) return bits;
  flags=HashVal(sym);
  words[0]=words[1]=words[2]=0;
  if (!flags || flags(p,33)) return bits;
  *p=1<<7;
  if (flags(p,33)==42) bits|=1<<21;
  *p=1<<8;
  if (flags(p,33)==42) bits|=1<<22;
  *p=1<<63;
  if (flags(p,33)==42) bits|=1<<23;
  *p=1<<33;
  if (flags(p,33)==42) bits|=1<<24;
  *p=0;
  words[2]=1;
  if (flags(p,33)==42) bits|=1<<25;
  words[2]=0;
  *p=1<<31;
  if (!flags(p,33)) bits|=1<<26;
  words[0]=1<<63;
  if (flags(p,-1)==42) bits|=1<<27;
  return bits;
}

Bool InlineDeclRejected()
{
  Bool rejected=FALSE,old_silent=Silent(TRUE);
  try {
    ExePutS2("I64 InlineBad(U8 *noreg p) {return *p;}");
  } catch {
    Fs->catch_except=TRUE;
    rejected=TRUE;
  }
  Silent(old_silent);
  return rejected;
}

U0 InlineMapProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/InlineBody.HC",inline_map_src,StrLen(inline_map_src)))
    return;
  ExeFile2("B:/InlineBody.HC");
  jit=InlineMapCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/InlineBody.HC\"\n",prelude);
  Bool ok=FileWrite("B:/InlineMap.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/InlineMap.PRJ","B:/InlineMap","B:/InlineMap.BIN.Z") ||
      !Load("B:/InlineMap.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/InlineMap");
  aot=InlineMapCheck(HTT_EXPORT_SYS_SYM);
  "Inline lines %X %X %d DONE\n",jit,aot,InlineDeclRejected;
}
