// Terry A. Davis's DayOfWeek adds CDATE_BASE_DAY_OF_WEEK, which is zero.
// OptPass789A still maps the statement to the next instruction.
U8 *empty_update_code=
    "public I64 EUPad(I64 x) {return x;}\n"
    "public I64 EUReg(I64 reg R12 x)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  x+=0;\n"
    "  x-=0;\n"
    "  x|=0;\n"
    "  x^=0;\n"
    "  x=x;\n"
    "  return GetRAX+x;\n"
    "}\n"
    "public I64 EUMem(I64 noreg x,U8 reg RSI *p)\n"
    "{\n"
    "  SetRAX(57);\n"
    "  x+=0;\n"
    "  x-=0;\n"
    "  p[1]|=0;\n"
    "  p[1]^=0;\n"
    "  p[2]&=0;\n"
    "  return GetRAX+x;\n"
    "}\n";

I64 EUOffsets(CHashSrcSym *sym,I64 first,I64 next)
{
  CDbgInfo *map=sym->dbg_info;
  I64 i,bits=0;
  if (!map || map->min_line>first || map->max_line<next) return -1;
  I64 addr=map->body[next-map->min_line];
  for (i=first;i<next;i++)
    if (addr && map->body[i-map->min_line]==addr)
      bits|=1<<(i-first);
  return bits;
}

I64 EUCheck(I64 kind)
{
  CHashSrcSym *sym;
  I64 (*r)(I64 x),(*m)(I64 x,U8 *p);
  I64 bits;
  U8 p[4];
  p[0]=5; p[1]=6; p[2]=7; p[3]=8;
  if (!(sym=HashFind("EUReg",Fs->hash_table,kind))) return -1;
  r=HashVal(sym);
  bits=EUOffsets(sym,5,10);
  if (r(-5)==37) bits|=32;
  if (!(sym=HashFind("EUMem",Fs->hash_table,kind))) return -1;
  m=HashVal(sym);
  bits|=EUOffsets(sym,15,19)<<8;
  if (m(4,p)==61) bits|=4096;
  if (p[0]==5 && p[1]==6 && !p[2] && p[3]==8) bits|=8192;
  return bits;
}

U0 EmptyUpdateProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/EU.HC",empty_update_code,StrLen(empty_update_code))) return;
  ExeFile2("B:/EU.HC");
  jit=EUCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/EU.HC\"\n",prelude);
  Bool ok=FileWrite("B:/EU.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/EU.PRJ","B:/EU","B:/EU.BIN.Z") ||
      !Load("B:/EU.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/EU");
  "Empty updates %X %X DONE\n",jit,EUCheck(HTT_EXPORT_SYS_SYM);
}
