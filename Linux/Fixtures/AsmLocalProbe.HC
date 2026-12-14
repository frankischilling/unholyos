// Compare register locals with Terry A. Davis's Compiler/OptPass3.HC.
// Kernel/Job.HC combines field stores, saved flags and wait loops.
U8 *ar_source=
    "class ARNode {I64 pad,code,flags;};\n"
    "ARNode ar_node;\n"
    "public I64 ARJob(I64 noreg seed)\n"
    "{\n"
    "  ARNode *p=&ar_node;\n"
    "  p->pad=seed;\n"
    "  p->code=7;\n"
    "  p->flags=seed+5;\n"
    "  PUSHFD\n"
    "  CLI\n"
    "  p->flags+=p->code;\n"
    "  POPFD\n"
    "  return p->flags+p->pad;\n"
    "}\n"
    "public I64 ARLoop(I64 noreg seed)\n"
    "{\n"
    "  I64 i=3,keep=seed;\n"
    "  while (i--) {\n"
    "    PAUSE\n"
    "    keep+=2;\n"
    "  }\n"
    "  return keep;\n"
    "}\n"
    "public I64 ARBlock(I64 noreg seed)\n"
    "{\n"
    "  I64 keep=seed*2;\n"
    "  asm {\n"
    "    PUSHFD\n"
    "    NOP\n"
    "    POPFD\n"
    "  }\n"
    "  return keep+4;\n"
    "}\n"
    "public I64 ARPinned(I64 noreg seed)\n"
    "{\n"
    "  I64 reg RSI pinned=seed; I64 keep=seed+2;\n"
    "  NOP\n"
    "  return keep+pinned;\n"
    "}\n"
    "public I64 ARFrame(I64 noreg seed)\n"
    "{\n"
    "  I64 noreg slot=seed; I64 keep=seed*3;\n"
    "  PAUSE\n"
    "  return slot+keep;\n"
    "}\n";

I64 ARCheck(U8 *name,U8 *local,I64 mask,I64 expected)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,mask);
  CHashFun *fun;
  CMemberLst *m;
  I64 bits=0,(*f)(I64 n);
  if (!sym || !(f=HashVal(sym))) return 0;
  if (f(15)==expected) bits|=1;
  if (mask==HTT_FUN) {
    fun=sym;
    m=MemberFind(local,fun);
    if (m && 0<=m->reg<16 && fun->used_reg_mask&(1<<m->reg))
      bits|=2;
    if ((m=MemberFind("seed",fun)) && !(0<=m->reg<16)) bits|=4;
  }
  return bits;
}

I64 ARChecks(I64 mask)
{
  CHashSrcSym *sym=HashFind("ARJob",Fs->hash_table,mask);
  CDbgInfo *map;
  I64 i,bits=ARCheck("ARJob","p",mask,42) |
      ARCheck("ARLoop","keep",mask,21)<<4 |
      ARCheck("ARBlock","keep",mask,34)<<8 |
      ARCheck("ARPinned","keep",mask,32)<<12 |
      ARCheck("ARFrame","keep",mask,60)<<16;
  if (!sym || !(map=sym->dbg_info) || map->min_line!=3 ||
      map->max_line<13) return -1;
  for (i=5;i<=13;i++)
    if (map->body[i-3]) bits|=1<<(i+16);
  return bits;
}

U0 AsmLocalProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/AR.HC",ar_source,StrLen(ar_source))) return;
  ExeFile2("B:/AR.HC");
  jit=ARChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/AR.HC\"\n",prelude);
  Bool ok=FileWrite("B:/AR.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/AR.PRJ","B:/AR","B:/AR.BIN.Z") ||
      !Load("B:/AR.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/AR");
  "Assembly locals %X %X DONE\n",jit,ARChecks(HTT_EXPORT_SYS_SYM);
}
