// Exercise the array forms in Terry A. Davis's Lex and BlkDevAdd.
U8 *index_frame_source=
    "class CIxEntry {U8 pad,value;};\n"
    "class CIxTable {I64 guard; CIxEntry cell[4];};\n"
    "public I64 IxLocal(I64 noreg n)\n"
    "{\n"
    "  U8 slot[4];\n"
    "  I64 i=0,keep=n*2;\n"
    "  slot[i++]=n+3;\n"
    "  slot[i++]=n+5;\n"
    "  if (i!=2 || slot[--i]!=n+5) return -1;\n"
    "  return keep+slot[--i];\n"
    "}\n"
    "public I64 IxWord(I64 noreg n)\n"
    "{\n"
    "  I64 slot=0,i=0,keep=n*2;\n"
    "  slot.u8[i++]=n+3;\n"
    "  slot.u8[i++]=1;\n"
    "  if (i!=2) return -1;\n"
    "  return keep+slot-256;\n"
    "}\n"
    "public I64 IxRows(I64 noreg n)\n"
    "{\n"
    "  CIxTable slot;\n"
    "  I64 i=3,keep=n*2;\n"
    "  slot.guard=37;\n"
    "  slot.cell[i--].value=n+3;\n"
    "  slot.cell[i].value=n+5;\n"
    "  if (slot.guard!=37 || i!=2 || slot.cell[i].value!=n+5) return -1;\n"
    "  return keep+slot.cell[++i].value;\n"
    "}\n";

I64 IxCheck(U8 *name,I64 kind)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  CHashFun *fun;
  CMemberLst *slot,*idx,*keep;
  I64 (*f)(I64 n);
  I64 bits=0;
  if (!sym || !(f=HashVal(sym))) return 0;
  if (f(13)==42 && !f(-1)) bits|=1;
  if (kind==HTT_FUN) {
    fun=sym;
    slot=MemberFind("slot",fun);
    idx=MemberFind("i",fun);
    keep=MemberFind("keep",fun);
    if (slot && (slot->reg<0 || slot->reg>=16)) bits|=2;
    if (idx && idx->reg>=0 && idx->reg<16 &&
        fun->used_reg_mask&(1<<idx->reg)) bits|=4;
    if (keep && keep->reg>=0 && keep->reg<16 &&
        fun->used_reg_mask&(1<<keep->reg)) bits|=8;
  }
  return bits;
}

I64 IxChecks(I64 kind)
{
  return IxCheck("IxLocal",kind) | IxCheck("IxWord",kind)<<4 |
         IxCheck("IxRows",kind)<<8;
}

U0 IndexFrameProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Ix.HC",index_frame_source,StrLen(index_frame_source))) return;
  ExeFile2("B:/Ix.HC");
  jit=IxChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/Ix.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Ix.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Ix.PRJ","B:/Ix","B:/Ix.BIN.Z") ||
      !Load("B:/Ix.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Ix");
  "Indexed frame %X %X DONE\n",jit,IxChecks(HTT_EXPORT_SYS_SYM);
}
