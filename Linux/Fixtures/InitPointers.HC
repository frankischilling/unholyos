// Compiler/PrsVar.HC::PrsVarInit treats a constant function offset
// differently from an initializer that needs a load-time assignment.
U8 *fr_source=
  "public I64i FrNext(I64i n) {return 3*n+3;}\n"
  "public I64i FrPrev(I64i n) {return 4*n-10;}\n"
  "I64i fr_value=42;\n"
  "I64i *fr_ptr=&fr_value;\n"
  "I64i (*fr_global)(I64i)=&FrNext;\n"
  "I64i (*fr_slots)(I64i)[2]={&FrPrev,&FrNext};\n"
  "public I64i FrEval(I64i n) {\n"
  "  static I64i (*inner)(I64i)=&FrPrev;\n"
  "  I64i bits=0;\n"
  "  if (fr_ptr==&fr_value && *fr_ptr==42) bits|=16;\n"
  "  if (n==0) return fr_global;\n"
  "  if (n==1) return &FrNext;\n"
  "  if (n==2) return inner;\n"
  "  if (n==3) return &FrPrev;\n"
  "  if (n==4) return fr_slots[0];\n"
  "  if (n==5) return fr_slots[1];\n"
  "  if (n==6) return fr_ptr;\n"
  "  if (n==7) return &fr_value;\n"
  "  if (fr_global==&FrNext && fr_global(n)==42) bits|=1;\n"
  "  if (inner==&FrPrev && inner(n)==42) bits|=2;\n"
  "  if (fr_slots[0]==&FrPrev && fr_slots[0](n)==42) bits|=4;\n"
  "  if (fr_slots[1]==&FrNext && fr_slots[1](n)==42) bits|=8;\n"
  "  return bits;\n"
  "}\n";

I64 FrCheck(I64 kind)
{
  CHashSrcSym *sym=HashFind("FrEval",Fs->hash_table,kind);
  I64 (*f)(I64),first,second,bits=0;
  if (!sym) return 0;
  f=HashVal(sym);
  if (!f) return 0;
  first=f(1);
  second=f(3);
  if (!first || !second || first==second) return 0;
  if (f(6) && f(6)==f(7)) bits|=1;
  if (kind==HTT_FUN) {
    if (f(0)==first && f(2)==second) bits|=2;
    if (f(4)==second && f(5)==first) bits|=4;
    if (f(13)==31) bits|=8;
  } else {
    // The first function starts at offset zero. Never call a raw offset.
    if (second>first && !f(0) && f(2)==second-first) bits|=2;
    if (f(4)==second-first && !f(5)) bits|=4;
    if (f(13)==16) bits|=8;
  }
  return bits;
}

U0 InitPointers()
{
  I64 jit,aot;
  if (!FileWrite("B:/Fr.HC",fr_source,StrLen(fr_source))) return;
  ExeFile2("B:/Fr.HC");
  jit=FrCheck(HTT_FUN);
  if (Cmp("B:/Fr.HC",,"B:/Fr.BIN.Z") || !Load("B:/Fr.BIN.Z",LDF_SILENT)) return;
  aot=FrCheck(HTT_EXPORT_SYS_SYM);
  "Init pointers %X %X DONE\n",jit,aot;
}

InitPointers;
