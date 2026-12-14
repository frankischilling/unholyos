// Terry A. Davis's OptPass4 and OptPass6 fold memory operands into
// assignments. Check both the result and the lines retained by OptPass789A.
U8 *store_line_code=
    "public I64 StorePad(I64 n) {return n;}\n"
    "public I64 StoreChain(I64 reg RSI *p,I64 reg RDI n)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[1]=p[2]=\n"
    "    p[3]=\n"
    "    n;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 StoreMath(I64 reg RSI *p,I64 reg RDI n)\n"
    "{\n"
    "  p[4]=p[1]&\n"
    "    255|n<<8;\n"
    "  p[5]=p[2]+\n"
    "    p[3];\n"
    "  p[6]=p[1]*\n"
    "    p[3];\n"
    "  return p[4];\n"
    "}\n"
    "public I64 StoreFloat(F64 reg R13 *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[2]=p[6]+\n"
    "    p[1];\n"
    "  p[3]=p[6]-\n"
    "    p[1];\n"
    "  p[4]=p[6]*\n"
    "    p[1];\n"
    "  p[5]=p[6]/\n"
    "    p[1];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 StoreBits(I64 reg RSI *p,I8 reg RDI *q)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[1]=q[1]=\n"
    "    255;\n"
    "  p[2]|=0x800;\n"
    "  p[2]&=~8;\n"
    "  p[2]^=3;\n"
    "  q[2]+=5;\n"
    "  q[3]-=2;\n"
    "  return GetRAX;\n"
    "}\n"
    "I64 store_flags[3];\n"
    "public I64 StoreWide()\n"
    "{\n"
    "  store_flags[1]=7;\n"
    "  store_flags[1]^=1<<45;\n"
    "  store_flags[1]+=4096;\n"
    "  return store_flags[1];\n"
    "}\n";

I64 StoreLineMask(CHashSrcSym *sym,I64 first,I64 last)
{
  CDbgInfo *map=sym->dbg_info;
  I64 i,bits=0;
  if (!map || map->min_line>first || map->max_line<last) return -1;
  for (i=first;i<=last;i++)
    if (map->body[i-map->min_line]) bits|=1<<(i-first);
  return bits;
}

I64 StoreLineCheck(I64 mask)
{
  CHashSrcSym *sym;
  I64 (*pair)(I64 *p,I64 n),(*flt)(F64 *p);
  I64 (*update)(I64 *p,I8 *q),(*wide)();
  I8 c[10];
  I64 a[8],bits;
  F64 b[7];
  MemSet(a,0,sizeof(a));
  b[6]=6.0; b[1]=2.0;
  if (!(sym=HashFind("StoreChain",Fs->hash_table,mask))) return -1;
  bits=StoreLineMask(sym,5,8);
  pair=HashVal(sym);
  if (pair(a,11)==42) bits|=16;
  if (a[1]==11 && a[2]==11 && a[3]==11 && !a[0] && !a[4]) bits|=32;
  if (!(sym=HashFind("StoreMath",Fs->hash_table,mask))) return -1;
  bits|=StoreLineMask(sym,12,18)<<8;
  pair=HashVal(sym);
  if (pair(a,2)==523 && a[5]==22 && a[6]==121 && !a[7]) bits|=0x8000;
  if (!(sym=HashFind("StoreFloat",Fs->hash_table,mask))) return -1;
  bits|=StoreLineMask(sym,23,31)<<16;
  flt=HashVal(sym);
  if (flt(b)==42) bits|=1<<25;
  if (b[2]==8.0 && b[3]==4.0 && b[4]==12.0 && b[5]==3.0) bits|=1<<26;
  MemSet(c,127,10);
  a[1]=0x123400;
  if (!(sym=HashFind("StoreBits",Fs->hash_table,mask))) return -1;
  update=HashVal(sym);
  if (update(a,c)==42) bits|=1<<27;
  if (a[1]==0x7F7F7F7F7F7F7FFF && c[1]==-1) bits|=1<<28;
  if (a[2]==2048 && a[3]==11) bits|=1<<29;
  if (c[0]==127 && c[2]==-124 && c[3]==125 && c[4]==127) bits|=1<<30;
  I64 lines=StoreLineMask(sym,36,43);
  if (!(sym=HashFind("StoreWide",Fs->hash_table,mask))) return -1;
  wide=HashVal(sym);
  if (wide()==0x200000001007) bits|=1<<31;
  return bits|lines<<32;
}

U0 StoreLineProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/StoreBody.HC",store_line_code,StrLen(store_line_code))) return;
  ExeFile2("B:/StoreBody.HC");
  jit=StoreLineCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/StoreBody.HC\"\n",prelude);
  Bool ok=FileWrite("B:/StoreLines.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/StoreLines.PRJ","B:/StoreLines","B:/StoreLines.BIN.Z") ||
      !Load("B:/StoreLines.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/StoreLines");
  aot=StoreLineCheck(HTT_EXPORT_SYS_SYM);
  "Store lines %X %X DONE\n",jit,aot;
}
