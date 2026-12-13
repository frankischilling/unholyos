// Compiler/PrsStmt.HC in Terry A. Davis's TempleOS attaches branches to
// the current token. Keep the delimiters and bodies on separate lines.
U8 *branch_lines_code=
    "public I64 BranchPad(I64 x) {return x;}\n"
    "public I64 BranchBody(I64 x)\n"
    "{\n"
    "  I64 i;\n"
    "  if (x>0)\n"
    "    x+=3;\n"
    "  else\n"
    "    x-=2;\n"
    "  for (i=0;\n"
    "      i<2\n"
    "      ;\n"
    "      i++)\n"
    "    x+=i;\n"
    "  do\n"
    "    x++;\n"
    "  while (x<3\n"
    "         )\n"
    "       ;\n"
    "  return x;\n"
    "}\n";

I64 BranchLinesCheck(I64 mask)
{
  CHashSrcSym *sym=HashFind("BranchBody",Fs->hash_table,mask);
  CDbgInfo *map;
  I64 (*body)(I64 x);
  I64 i,bits=0;
  if (!sym || !(map=sym->dbg_info) || map->min_line!=2 ||
      map->max_line<19) return 0;
  for (i=5;i<=19;i++)
    if (map->body[i-map->min_line]) bits|=1<<(i-5);
  body=HashVal(sym);
  if (body && body(5)==10 && body(-2)==3) bits|=0x8000;
  return bits;
}

U0 BranchLineProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/BranchBody.HC",branch_lines_code,StrLen(branch_lines_code)))
    return;
  ExeFile2("B:/BranchBody.HC");
  jit=BranchLinesCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/BranchBody.HC\"\n",prelude);
  Bool ok=FileWrite("B:/BranchLines.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/BranchLines.PRJ","B:/BranchLines","B:/BranchLines.BIN.Z") ||
      !Load("B:/BranchLines.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/BranchLines");
  aot=BranchLinesCheck(HTT_EXPORT_SYS_SYM);
  "Branch lines %X %X DONE\n",jit,aot;
}
