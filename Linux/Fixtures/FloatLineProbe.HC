// Terry A. Davis's OptBrZero folds the comparison into its branch.
// Keep condition and body lines separate so the debugger can tell them apart.
U8 *float_line_code=
    "public I64 FLinePad(I64 a) {return a;}\n"
    "public I64 FLineFrame(F64 a,F64 b)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  if (a<b)\n"
    "    return GetRAX;\n"
    "  if (a>=1.5)\n"
    "    return GetRAX+1;\n"
    "  return GetRAX+2;\n"
    "}\n"
    "public I64 FLineRegs(I64 reg RSI a,I64 reg R13 b)\n"
    "{\n"
    "  SetRAX(37);\n"
    "  if (a(F64)>b(F64))\n"
    "    return GetRAX;\n"
    "  if (a(F64)<=0.0)\n"
    "    return GetRAX+1;\n"
    "  return GetRAX+2;\n"
    "}\n"
    "public I64 FLineMixed(I64 reg RDI a,F64 b)\n"
    "{\n"
    "  SetRAX(53);\n"
    "  if (b<a(F64))\n"
    "    return GetRAX;\n"
    "  if (a(F64)<b)\n"
    "    return GetRAX+1;\n"
    "  return GetRAX+2;\n"
    "}\n"
    "public I64 FLineTest(F64 a)\n"
    "{\n"
    "  if (a)\n"
    "    return 1;\n"
    "  return 0;\n"
    "}\n"
    "public I64 FLineNamed(F64 reg R10 x,F64 reg y)\n"
    "{\n"
    "  F64 reg R14 sum=x;\n"
    "  sum+=y;\n"
    "  SetRAX(71);\n"
    "  if (sum>x)\n"
    "    return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "public I64 FLineCopy(F64 reg R13 x,F64 noreg y,F64 reg RSI *p)\n"
    "{\n"
    "  F64 reg R11 z;\n"
    "  SetRAX(79);\n"
    "  z=x; p[0]=z;\n"
    "  x=y; p[1]=x;\n"
    "  z=1.25; p[2]=z;\n"
    "  return GetRAX;\n"
    "}\n";

I64 FLineMask(CHashSrcSym *sym,I64 first,I64 count)
{
  CDbgInfo *map=sym->dbg_info;
  I64 i,bits=0;
  if (!map || map->min_line>first || map->max_line<first+count-1) return -1;
  for (i=0;i<count;i++)
    if (map->body[first+i-map->min_line]) bits|=1<<i;
  return bits;
}

I64 FLineCheck(I64 mask)
{
  CHashSrcSym *sym;
  I64 (*frame)(F64 a,F64 b),(*regs)(I64 a,I64 b);
  I64 (*mixed)(I64 a,F64 b),(*test)(F64 a);
  I64 (*copy)(F64 a,F64 b,F64 *p);
  F64 p[3];
  CHashFun *fun;
  CMemberLst *x,*y,*sum;
  F64 a=-1.0,b=2.0,c=1.0;
  I64 bits;
  if (!(sym=HashFind("FLineFrame",Fs->hash_table,mask))) return -1;
  bits=FLineMask(sym,5,5);
  frame=HashVal(sym);
  if (frame(a,b)==42 && frame(b,a)==43 && frame(c,a)==44) bits|=32;
  if (!(sym=HashFind("FLineRegs",Fs->hash_table,mask))) return -1;
  bits|=FLineMask(sym,14,5)<<8;
  regs=HashVal(sym);
  if (regs(b(I64),a(I64))==37 && regs(a(I64),b(I64))==38 &&
      regs(c(I64),b(I64))==39) bits|=1<<13;
  if (!(sym=HashFind("FLineMixed",Fs->hash_table,mask))) return -1;
  bits|=FLineMask(sym,23,5)<<16;
  mixed=HashVal(sym);
  if (mixed(b(I64),a)==53 && mixed(a(I64),b)==54 &&
      mixed(c(I64),c)==55) bits|=1<<21;
  if (!(sym=HashFind("FLineTest",Fs->hash_table,mask))) return -1;
  bits|=FLineMask(sym,31,3)<<24;
  test=HashVal(sym);
  if (test(a) && !test(0.0)) bits|=1<<27;
  if (test(0x8000000000000000(F64))) bits|=1<<28;
  if (!(sym=HashFind("FLineNamed",Fs->hash_table,mask))) return -1;
  frame=HashVal(sym);
  if (frame(a,b)==71 && frame(b,a)==72) bits|=1<<29;
  if (mask==HTT_FUN) {
    fun=sym;
    x=MemberFind("x",fun); y=MemberFind("y",fun); sum=MemberFind("sum",fun);
    if (x && x->reg==10 && sum && sum->reg==14) bits|=1<<30;
    if (y && 0<=y->reg<16 && Bt(&fun->used_reg_mask,y->reg)) bits|=1<<31;
  }
  if (!(sym=HashFind("FLineCopy",Fs->hash_table,mask))) return -1;
  copy=HashVal(sym);
  MemSet(p,0,sizeof(p));
  if (copy(0x8000000000000000(F64),0x7FF8000000000023(F64),p)==79) bits|=1<<32;
  if (p[0](I64)==0x8000000000000000 && p[1](I64)==0x7FF8000000000023 &&
      p[2]==1.25) bits|=1<<33;
  return bits;
}

U0 FloatLineProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/FLine.HC",float_line_code,StrLen(float_line_code))) return;
  ExeFile2("B:/FLine.HC");
  jit=FLineCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/FLine.HC\"\n",prelude);
  Bool ok=FileWrite("B:/FLine.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/FLine.PRJ","B:/FLine","B:/FLine.BIN.Z") ||
      !Load("B:/FLine.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/FLine");
  aot=FLineCheck(HTT_EXPORT_SYS_SYM);
  "Float lines %X %X DONE\n",jit,aot;
}
