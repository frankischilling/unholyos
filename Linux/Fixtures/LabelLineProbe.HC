// Terry A. Davis's Compiler/PrsStmt.HC emits IC_LABEL before it reads
// the colon. Leave space before both forward and backward targets.
U8 *label_body=
    "public I64 LabelPad(I64 n) {return n;}\n"
    "public I64 LabelBody(I64 n)\n"
    "{\n"
    "  I64 sum=0;\n"
    "  if (n<=0) goto finished;\n"
    "\n"
    "  repeat_here:\n"
    "  sum+=n;\n"
    "  if (--n) goto repeat_here;\n"
    "  sum++;\n"
    "\n"
    "  finished\n"
    "  :\n"
    "  return sum;\n"
    "}\n";

I64 LabelLinesCheck(I64 mask)
{
  CHashSrcSym *sym=HashFind("LabelBody",Fs->hash_table,mask);
  CDbgInfo *map;
  I64 (*body)(I64 n);
  I64 i,bits=0;
  if (!sym || !(map=sym->dbg_info) || map->min_line!=2 ||
      map->max_line<14) return 0;
  for (i=4;i<=14;i++)
    if (map->body[i-map->min_line]) bits|=1<<(i-4);
  body=HashVal(sym);
  if (body && !body(0) && body(4)==11) bits|=0x800;
  return bits;
}

U0 LabelLineProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/LabelBody.HC",label_body,StrLen(label_body))) return;
  ExeFile2("B:/LabelBody.HC");
  jit=LabelLinesCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/LabelBody.HC\"\n",prelude);
  Bool ok=FileWrite("B:/LabelLines.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/LabelLines.PRJ","B:/LabelLines","B:/LabelLines.BIN.Z") ||
      !Load("B:/LabelLines.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/LabelLines");
  aot=LabelLinesCheck(HTT_EXPORT_SYS_SYM);
  "Label lines %X %X DONE\n",jit,aot;
}
