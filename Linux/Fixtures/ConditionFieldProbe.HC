// Exercise field branches and loop exits in Terry A. Davis's
// Compiler/OptPass012.HC, Compiler/OptPass4.HC and Compiler/BackB.HC.
U8 *cf_code=
    "class CFCell {I64 pad,flags;U8 ready;};\n"
    "CFCell cf_target;\n"
    "public I64 CFFields(I64 n)\n"
    "{\n"
    "  cf_target.flags=n;\n"
    "  cf_target.ready=n;\n"
    "  asm {\n"
    "    NOP\n"
    "  }\n"
    "  SetRAX(42);\n"
    "  if (cf_target.ready)\n"
    "    return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "public I64 CFMask(I64 n)\n"
    "{\n"
    "  cf_target.flags=n;\n"
    "  asm {\n"
    "    NOP\n"
    "  }\n"
    "  SetRAX(42);\n"
    "  if (cf_target.flags&4)\n"
    "    return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "public I64 CFRead(I64 n)\n"
    "{\n"
    "  cf_target.flags=n;\n"
    "  asm {\n"
    "    NOP\n"
    "  }\n"
    "  if (cf_target.flags)\n"
    "    return 3;\n"
    "  return 5;\n"
    "}\n"
    "public I64 CFExit(I64 n)\n"
    "{\n"
    "  while (n) {\n"
    "    NOP\n"
    "    n+=2;\n"
    "    break;\n"
    "  }\n"
    "  return n;\n"
    "}\n"
    "public I64 CFGoto(I64 n)\n"
    "{\n"
    "  NOP\n"
    "  while (n) {\n"
    "    if (n>4) {\n"
    "      n+=10;\n"
    "      goto cf_end;\n"
    "    } else {\n"
    "      n+=20;\n"
    "      goto cf_end;\n"
    "    }\n"
    "  }\n"
    "cf_end:\n"
    "  return n;\n"
    "}\n";

I64 CFCheck(I64 mask)
{
  I64 i,bits=0,(*f)(I64 n);
  CHashSrcSym *sym;
  CDbgInfo *map;
  if (!(sym=HashFind("CFFields",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->min_line!=3 || map->max_line<13) return -1;
  f=HashVal(sym);
  if (f(7)==42 && f(256)==43) bits|=1<<0;
  for (i=5;i<=13;i++)
    if (map->body[i-3]) bits|=1<<i;
  if (!(sym=HashFind("CFMask",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->min_line!=15 || map->max_line<24) return -2;
  f=HashVal(sym);
  if (f(4)==42 && f(2)==43) bits|=1<<1;
  for (i=17;i<=24;i++)
    if (map->body[i-15]) bits|=1<<i;
  if (!(sym=HashFind("CFRead",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->min_line!=26 || map->max_line<34) return -3;
  f=HashVal(sym);
  if (f(1)==3 && f(0)==5) bits|=1<<2;
  for (i=28;i<=34;i++)
    if (map->body[i-26]) bits|=1<<i;
  if (!(sym=HashFind("CFExit",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->min_line!=36 || map->max_line<43) return -4;
  f=HashVal(sym);
  if (f(4)==6 && !f(0)) bits|=1<<3;
  for (i=38;i<=43;i++)
    if (map->body[i-36]) bits|=1<<i;
  if (!(sym=HashFind("CFGoto",Fs->hash_table,mask)) ||
      !(map=sym->dbg_info) || map->min_line!=45 || map->max_line<58) return -5;
  f=HashVal(sym);
  if (f(6)==16 && f(3)==23 && !f(0)) bits|=1<<4;
  for (i=47;i<=58;i++)
    if (map->body[i-45]) bits|=1<<i;
  return bits;
}

U0 ConditionFieldProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/CF.HC",cf_code,StrLen(cf_code))) return;
  ExeFile2("B:/CF.HC");
  jit=CFCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/CF.HC\"\n",prelude);
  Bool ok=FileWrite("B:/CF.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/CF.PRJ","B:/CF","B:/CF.BIN.Z") ||
      !Load("B:/CF.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/CF");
  "Condition fields %X %X DONE\n",jit,CFCheck(HTT_EXPORT_SYS_SYM);
}
