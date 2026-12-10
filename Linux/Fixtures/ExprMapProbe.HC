// Exercises expression source lines from Terry A. Davis's
// Compiler/PrsLib.HC, Compiler/OptPass789A.HC and Kernel/FunSeg.HC.
U8 *expr_map_code=
    "public I64 ExprMapPad(I64 x) {return x;}\n"
    "I64 ExprMapTerm(I64 x) {return x*3;}\n"
    "public I64 ExprMapBody(I64 x,I64 y,I64 z)\n"
    "{\n"
    "  return\n"
    "      ExprMapTerm(x)+\n"
    "      ExprMapTerm(y)+\n"
    "      ExprMapTerm(z);\n"
    "}\n";

I64 ExprMapCheck(CHashSrcSym *sym)
{
  CDbgInfo *map;
  U32 a,b,c;
  I64 checks=0;
  U8 *link;
  if (!sym || !(map=sym->dbg_info) || map->min_line>6 || map->max_line<8)
    return 0;
  a=map->body[6-map->min_line];
  b=map->body[7-map->min_line];
  c=map->body[8-map->min_line];
  if (a && b && c && a!=b && a!=c && b!=c)
    checks|=1;
  if (a && b && c && SrcLineNum(a)==6 && SrcLineNum(b)==7 &&
      SrcLineNum(c)==8)
    checks|=2;
  if (b) {
    link=SrcEdLink(b);
    if (link && !StrCmp(link,"FL:B:/ExprMapCode.HC,7"))
      checks|=4;
    Free(link);
  }
  if (checks!=7)
    "Expression lines %d %d %d, PCs %X %X %X\n",
        SrcLineNum(a),SrcLineNum(b),SrcLineNum(c),a,b,c;
  return checks;
}

Bool ExprMapSizeCheck(CHashSrcSym *sym,U8 *expression)
{
  CDbgInfo *map;
  if (!sym || !(map=sym->dbg_info) || map->max_line<map->min_line)
    return FALSE;
  I64 size=map->body[map->max_line+1-map->min_line]-map->body[0];
  return size>0 && ExePutS(expression)==size;
}

U0 ExprMapProbe(Bool reference_headers=FALSE)
{
  U8 *project,*prelude="";
  I64 jit=0,aot=0;
  if (!FileWrite("B:/ExprMapCode.HC",expr_map_code,StrLen(expr_map_code)))
    return;
  ExeFile2("B:/ExprMapCode.HC");
  jit=ExprMapCheck(HashFind("ExprMapBody",Fs->hash_table,HTT_FUN));
  if (ExprMapSizeCheck(HashFind("ExprMapBody",Fs->hash_table,HTT_FUN),
                       "sizeof(ExprMapBody);"))
    jit|=8;
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/ExprMapCode.HC\"\n"
                    "public I64 ExprMapAOTOnly(I64 x) {return x+17;}\n",prelude);
  Bool saved=FileWrite("B:/ExprMapCode.PRJ",project,StrLen(project))>0;
  Free(project);
  if (saved && !Cmp("B:/ExprMapCode.PRJ","B:/ExprMapCode","B:/ExprMapCode.BIN.Z") &&
      Load("B:/ExprMapCode.BIN.Z",LDF_SILENT)) {
    MapFileLoad("B:/ExprMapCode");
    aot=ExprMapCheck(HashFind("ExprMapBody",Fs->hash_table,HTT_EXPORT_SYS_SYM));
    if (ExprMapSizeCheck(HashFind("ExprMapAOTOnly",Fs->hash_table,HTT_EXPORT_SYS_SYM),
                         "sizeof ExprMapAOTOnly;"))
      aot|=8;
  }
  "Expression JIT %X\nExpression AOT %X\n",jit,aot;
}
