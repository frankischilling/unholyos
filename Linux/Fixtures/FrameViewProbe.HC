// Terry A. Davis's OptPass789A writes different widths through ptr.
// PrsAsmInst and OptPass3 use bit operations on local masks.
U8 *view_source=
    "public I64 ViewStore(U8 noreg *dst,I64 noreg bit)\n"
    "{\n"
    "  U8 *ptr=dst;\n"
    "  I64 mask=0,keep=bit+9;\n"
    "  *ptr(U16 *)++=0x1234;\n"
    "  *ptr++=0x56;\n"
    "  Bts(&mask,bit);\n"
    "  if (ptr!=dst+3 || !Bt(&mask,bit)) return 0;\n"
    "  lock Btc(&mask,bit);\n"
    "  if (mask) return 0;\n"
    "  return keep;\n"
    "}\n";

I64 ViewCheck(I64 kind)
{
  CHashSrcSym *sym=HashFind("ViewStore",Fs->hash_table,kind);
  CHashFun *fun;
  CMemberLst *ptr,*mask,*keep;
  I64 (*f)(U8 *dst,I64 bit);
  I64 result=0,word=0;
  if (!sym || !(f=HashVal(sym))) return 0;
  if (f(&word,0)==9 && word==0x561234) result|=1;
  word=-1;
  if (f(&word,63)==72 && word.u32[0]==0xFF561234) result|=2;
  if (kind==HTT_FUN) {
    fun=sym;
    ptr=MemberFind("ptr",fun);
    mask=MemberFind("mask",fun);
    keep=MemberFind("keep",fun);
    if (mask && (mask->reg<0 || mask->reg>=16)) result|=4;
    if (ptr && ptr->reg>=0 && ptr->reg<16) result|=8;
    if (keep && keep->reg>=0 && keep->reg<16) result|=16;
  } else if (f(&word,8)==17) result|=4;
  return result;
}

U0 FrameViewProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/View.HC",view_source,StrLen(view_source))) return;
  ExeFile2("B:/View.HC");
  jit=ViewCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/View.HC\"\n",prelude);
  Bool ok=FileWrite("B:/View.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/View.PRJ","B:/View","B:/View.BIN.Z") ||
      !Load("B:/View.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/View");
  "Frame views %X %X DONE\n",jit,ViewCheck(HTT_EXPORT_SYS_SYM);
}
