// Terry A. Davis's Compiler/PrsStmt.HC adds IC_ENTER at the opening
// token and the shared IC_LABEL and IC_LEAVE after the closing brace.
I64 FrameLineCheck(U8 *name,I64 mask,I64 line,Bool another=FALSE)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,mask);
  CDbgInfo *map;
  I64 checks=0;
  if (!sym || !(map=sym->dbg_info) || map->min_line!=line ||
      map->max_line!=line+5) return 0;
  U8 *entry=HashVal(sym);
  I64 opening=1;
  if (line!=1) opening=2;
  if (!entry) return 0;
  if (line==1 && mask==HTT_EXPORT_SYS_SYM) {
    // MapFileLoad leaves zero offsets untouched, including the first
    // function at the start of this module.
    if (!map->body[0]) checks|=1;
    if (!map->body[opening]) checks|=2;
  } else {
    if (map->body[0]==entry && SrcLineNum(entry)==line) checks|=1;
    if (map->body[opening]==entry) checks|=2;
  }
  if ((line==1 && map->body[2]>entry || line!=1 && !map->body[1]) &&
      map->body[3]>entry) checks|=4;
  if (!map->body[4]) checks|=8;
  if (another) {
    if (!map->body[5]) checks|=16;
    if (map->body[6]>map->body[3]) checks|=32;
  } else if (map->body[5]>map->body[3] && map->body[6]>map->body[5]) {
    checks|=16;
    if (SrcLineNum(map->body[5])==line+5) checks|=32;
  }
  return checks;
}

I64 FrameLineRun(Bool aot,Bool reference_headers,Bool another=FALSE)
{
  U8 *first="FrameJIT",*second="SplitJIT";
  if (aot) {first="FrameAOT";second="SplitAOT";}
  if (another) {first="FrameMore";second="SplitMore";}
  U8 *src=MStrPrint("public I64 %s(I64 x)\n"
                    "{\n"
                    "  x=x*3;\n"
                    "  return x;\n"
                    "}\n"
                    "\n"
                    "public I64 %s(I64 x,\n"
                    "               I64 y)\n"
                    "{\n"
                    "  return x+y;\n"
                    "}\n",first,second);
  Bool okay=FileWrite("B:/FrameLines.HC",src,StrLen(src))>0;
  Free(src);
  if (!okay) return 0;
  I64 mask=HTT_FUN;
  if (aot) {
    U8 *prelude="",*tail="",*project,*extra=";\n";
    U8 *base="B:/FrameLines",*module="B:/FrameLines.BIN.Z";
    if (reference_headers)
      prelude="#include \"::/Kernel/KernelA.HH\"\n";
    if (another) {
      if (!FileWrite("B:/Tail.HC",extra,StrLen(extra))) return 0;
      tail="#include \"B:/Tail.HC\"\n";
      base="B:/FrameMore";
      module="B:/FrameMore.BIN.Z";
    }
    project=MStrPrint("%s#include \"B:/FrameLines.HC\"\n%s",prelude,tail);
    okay=FileWrite("B:/FrameLines.PRJ",project,StrLen(project))>0;
    Free(project);
    if (!okay || Cmp("B:/FrameLines.PRJ",base,module) ||
        !Load(module,LDF_SILENT)) return 0;
    MapFileLoad(base);
    mask=HTT_EXPORT_SYS_SYM;
  } else
    ExeFile2("B:/FrameLines.HC");
  return FrameLineCheck(first,mask,1)+(FrameLineCheck(second,mask,7,another)<<6);
}

U0 FrameLineProbe(Bool reference_headers=FALSE)
{
  I64 jit=FrameLineRun(FALSE,reference_headers);
  I64 aot=FrameLineRun(TRUE,reference_headers);
  I64 more=FrameLineRun(TRUE,reference_headers,TRUE);
  "Frame maps %X %X %X DONE\n",jit,aot,more;
}
