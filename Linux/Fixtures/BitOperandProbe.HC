// Terry A. Davis's BackB.HC::ICBitOps clears RAX only for a used result.
U8 *bit_operand_code=
    "class BORec {I64 pad,bits;};\n"
    "I64 bo_global;\n"
    "public I64 BOReg(I64 reg RSI *p,I64 reg R13 i)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  Bts(p,3);\n"
    "  LBtc(p,i);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 BOMem(I64 noreg *p,I64 noreg i)\n"
    "{\n"
    "  SetRAX(43);\n"
    "  LBts(p,i);\n"
    "  Btr(p,3);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 BOField(BORec reg RSI *p,I64 reg R14 i)\n"
    "{\n"
    "  SetRAX(44);\n"
    "  Btc(&p->bits,\n"
    "      i);\n"
    "  LBtr(&p->bits,32);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 BOFrame(I64 noreg x)\n"
    "{\n"
    "  SetRAX(45);\n"
    "  Bts(&x,31);\n"
    "  return GetRAX+x;\n"
    "}\n"
    "public I64 BOGlobal()\n"
    "{\n"
    "  bo_global=0;\n"
    "  SetRAX(46);\n"
    "  LBts(&bo_global,50);\n"
    "  return GetRAX+bo_global;\n"
    "}\n"
    "public I64 BOValue(BORec reg R13 *p,I64 reg R12 i)\n"
    "{\n"
    "  I64 x=Bt(&p->bits,\n"
    "           i);\n"
    "  return x+2*Bt(&p->bits,1)+4*Btr(&p->bits,63);\n"
    "}\n"
    "public I64 BOBranch(BORec reg R13 *p)\n"
    "{\n"
    "  SetRAX(47);\n"
    "  if (Bt(&p->bits,1)) return GetRAX;\n"
    "  return GetRAX+1;\n"
    "}\n"
    "public I64 BOFlags(I64 reg RSI *p)\n"
    "{\n"
    "  Btc(p,1);\n"
    "  return GetRFlags&1;\n"
    "}\n"
    "public I64 BOHigh(I64 reg R10 *p)\n"
    "{\n"
    "  SetRAX(48);\n"
    "  LBts(p,65);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 BOIndex(I64 reg RSI *p,I64 reg R10 i)\n"
    "{\n"
    "  SetRAX(49);\n"
    "  Btc(&p[i],2);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 BOOffset(BORec reg R13 *p)\n"
    "{\n"
    "  SetRAX(50);\n"
    "  Btc(&p->bits,3);\n"
    "  return GetRAX;\n"
    "}\n"
    "I64 BOChange(I64 **q)\n"
    "{\n"
    "  *q+=1;\n"
    "  return 4;\n"
    "}\n"
    "public I64 BOCall(I64 noreg *p)\n"
    "{\n"
    "  return Bts(p,BOChange(&p));\n"
    "}\n"
    "I64 bo_w=32,bo_h=2;\n"
    "public I64 BOPlot(U8 *p,I64 x,I64 y,I64)\n"
    "{\n"
    "  if (0<=x<bo_w && 0<=y<bo_h)\n"
    "    Bts(p,y*bo_w+x);\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 BOAdd(I64 reg RSI *p,I64 reg RDI i)\n"
    "{\n"
    "  SetRAX(55);\n"
    "  Bts(p,i+2);\n"
    "  return GetRAX;\n"
    "}\n";

Bool BOMapped(CHashSrcSym *sym,I64 line)
{
  CDbgInfo *m=sym->dbg_info;
  return m && m->min_line<=line && m->max_line>line &&
         !m->body[line-m->min_line] && m->body[line+1-m->min_line];
}

I64 BOResult(I64 kind)
{
  CHashSrcSym *sym;
  I64 (*f)(I64 *p,I64 i),(*g)(I64 x),(*h)(),(*k)(I64 *p);
  I64 p[3],bits=0;
  p[0]=0;p[1]=0;p[2]=99;
  if (!(sym=HashFind("BOReg",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  if (f(p,65)==42) bits|=1;
  if (p[0]==8 && p[1]==2) bits|=2;
  if (!(sym=HashFind("BOMem",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  if (f(p,32)==43) bits|=4;
  if (p[0]==0x100000000 && p[1]==2) bits|=8;
  if (!(sym=HashFind("BOField",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  p[1]=0x100000000;
  if (f(p,1)==44) bits|=16;
  if (p[0]==0x100000000 && p[1]==2 && p[2]==99) bits|=32;
  if (BOMapped(sym,20)) bits|=64;
  if (!(sym=HashFind("BOFrame",Fs->hash_table,kind))) return -1;
  g=HashVal(sym);
  if (g(1)==0x8000002E) bits|=128;
  if (!(sym=HashFind("BOGlobal",Fs->hash_table,kind))) return -1;
  h=HashVal(sym);
  if (h()==0x400000000002E) bits|=256;
  if (!(sym=HashFind("BOValue",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  p[1]=0x8000000000000002;
  if (f(p,1)==7 && p[1]==2) bits|=512;
  CDbgInfo *m=sym->dbg_info;
  if (m && m->min_line<=40 && m->max_line>=41 &&
      m->body[40-m->min_line] &&
      m->body[40-m->min_line]==m->body[41-m->min_line]) bits|=1024;
  if (!(sym=HashFind("BOBranch",Fs->hash_table,kind))) return -1;
  k=HashVal(sym);
  I64 addr=&p[1];
  if (k(p)==addr) bits|=2048;
  p[1]=0;
  if (k(p)==addr+1) bits|=4096;
  if (!(sym=HashFind("BOFlags",Fs->hash_table,kind))) return -1;
  k=HashVal(sym);
  if (!k(p) && k(p)) bits|=8192;
  if (!(sym=HashFind("BOHigh",Fs->hash_table,kind))) return -1;
  k=HashVal(sym);
  if (k(p)==48 && p[1]==2) bits|=16384;
  if (!(sym=HashFind("BOIndex",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  if (f(p,1)==49 && p[1]==6) bits|=32768;
  if (!(sym=HashFind("BOOffset",Fs->hash_table,kind))) return -1;
  k=HashVal(sym);
  if (k(p)==addr && p[1]==14) bits|=65536;
  if (!(sym=HashFind("BOCall",Fs->hash_table,kind))) return -1;
  k=HashVal(sym);
  if (!k(p) && k(p) && p[1]==30 && p[0]==0x100000000 && p[2]==99) bits|=131072;
  I64 (*plot)(U8 *p,I64 x,I64 y,I64 z);
  if (!(sym=HashFind("BOPlot",Fs->hash_table,kind))) return -1;
  plot=HashVal(sym);
  p[0]=0;
  if (plot(p,3,1,0)==32 && !plot(p,5,0,0) &&
      plot(p,0,1,0)==32 && p[0]==0x900000020) bits|=262144;
  if (!(sym=HashFind("BOAdd",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  if (f(p,0)==55 && p[0]==0x900000024) bits|=524288;
  return bits;
}

U0 BitOperandProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/BO.HC",bit_operand_code,StrLen(bit_operand_code))) return;
  ExeFile2("B:/BO.HC");
  jit=BOResult(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/BO.HC\"\n",prelude);
  Bool ok=FileWrite("B:/BO.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/BO.PRJ","B:/BO","B:/BO.BIN.Z") ||
      !Load("B:/BO.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/BO");
  "Bit operands %X %X DONE\n",jit,BOResult(HTT_EXPORT_SYS_SYM);
}
