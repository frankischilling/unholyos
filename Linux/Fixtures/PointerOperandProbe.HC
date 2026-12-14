// Compare register indirection and RIP-relative loads from Terry A. Davis's
// Compiler/OptPass4.HC with a pointer that needs a separate address load.
U8 *pointer_operand_code=
    "I64 po_cell;\n"
    "I64 POChange(I64 *p) {*p=12;return 3;}\n"
    "public I64 POCheck(I64 reg RSI *p,I64 noreg *q)\n"
    "{\n"
    "  I64 bits=0;\n"
    "  *p=5; if (*p+POChange(p)==15) bits|=1;\n"
    "  *p=5; if (*p-POChange(p)==9) bits|=2;\n"
    "  *p=5; if (*p*POChange(p)==36) bits|=4;\n"
    "  *p=5; if (*p/POChange(p)==4) bits|=8;\n"
    "  *p=5; if (*p==POChange(p)*4) bits|=16;\n"
    "  *p=5; if (*p>POChange(p)*2) bits|=32;\n"
    "  *p=5; if (POChange(p)-*p==-9) bits|=64;\n"
    "  *q=5; if (*q+POChange(q)==8) bits|=128;\n"
    "  po_cell=5; if (po_cell+POChange(&po_cell)==15) bits|=256;\n"
    "  po_cell=5; if (po_cell-POChange(&po_cell)==9) bits|=512;\n"
    "  po_cell=5; if (po_cell*POChange(&po_cell)==36) bits|=1024;\n"
    "  po_cell=5; if (po_cell/POChange(&po_cell)==4) bits|=2048;\n"
    "  po_cell=5; if (po_cell==POChange(&po_cell)*4) bits|=4096;\n"
    "  po_cell=5; if (po_cell>POChange(&po_cell)*2) bits|=8192;\n"
    "  po_cell=5; if (POChange(&po_cell)-po_cell==-9) bits|=16384;\n"
    "  return bits;\n"
    "}\n"
    "public I64 POByte(U8 reg R13 *p,I64 reg RSI *q)\n"
    "{\n"
    "  return *p+\n"
    "       POChange(q);\n"
    "}\n";

I64 POResult(I64 kind)
{
  CHashSrcSym *sym;
  I64 (*f)(I64 *p,I64 *q),(*b)(U8 *p,I64 *q);
  I64 p=0,bits;
  CDbgInfo *map;
  if (!(sym=HashFind("POCheck",Fs->hash_table,kind))) return -1;
  f=HashVal(sym);
  bits=f(&p,&p);
  if (!(sym=HashFind("POByte",Fs->hash_table,kind))) return -1;
  b=HashVal(sym);
  p=5;
  if (b(&p,&p)==15) bits|=32768;
  map=sym->dbg_info;
  if (map && map->min_line<=25 && map->max_line>=26 &&
      !map->body[25-map->min_line] && map->body[26-map->min_line]) bits|=65536;
  return bits;
}

U0 PointerOperandProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/PO.HC",pointer_operand_code,StrLen(pointer_operand_code))) return;
  ExeFile2("B:/PO.HC");
  jit=POResult(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/PO.HC\"\n",prelude);
  Bool ok=FileWrite("B:/PO.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/PO.PRJ","B:/PO","B:/PO.BIN.Z") ||
      !Load("B:/PO.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/PO");
  "Pointer operands %X %X DONE\n",jit,POResult(HTT_EXPORT_SYS_SYM);
}
