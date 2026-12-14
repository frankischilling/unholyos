// Terry A. Davis's OptPass3.HC counts the addresses of each member.
// Keep the unaddressed local live across a write through the pointer.
U8 *frame_call_source=
    "public U0 SlotWrite(I64 *p,I64 n) {*p=n+3;}\n"
    "public I64 SlotLocal(I64 noreg seed)\n"
    "{\n"
    "  I64 slot=0,keep=seed*2;\n"
    "  SlotWrite(&slot,seed);\n"
    "  return keep+slot;\n"
    "}\n"
    "public I64 SlotArg(I64 slot)\n"
    "{\n"
    "  I64 keep=slot*2;\n"
    "  SlotWrite(&slot,slot);\n"
    "  return keep+slot;\n"
    "}\n"
    "public I64 SlotArray(I64 noreg seed)\n"
    "{\n"
    "  I64 slot[2],keep=seed*2;\n"
    "  SlotWrite(slot,seed);\n"
    "  return keep+slot[0];\n"
    "}\n";

I64 SlotCheck(U8 *name,I64 mask)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,mask);
  CHashFun *fun;
  CMemberLst *keep,*slot;
  I64 (*f)(I64 seed);
  I64 bits=0;
  if (!sym) return 0;
  f=HashVal(sym);
  if (f && f(13)==42 && f(-1)==0) bits|=1;
  if (mask==HTT_FUN) {
    fun=sym;
    keep=MemberFind("keep",fun);
    slot=MemberFind("slot",fun);
    if (keep && keep->reg>=0 && keep->reg<16 &&
        fun->used_reg_mask&(1<<keep->reg)) bits|=2;
    if (slot && (slot->reg<0 || slot->reg>=16)) bits|=4;
  }
  return bits;
}

I64 SlotChecks(I64 mask)
{
  return SlotCheck("SlotLocal",mask) | SlotCheck("SlotArg",mask)<<4 |
         SlotCheck("SlotArray",mask)<<8;
}

U0 CallFrameProbe(Bool reference_headers=FALSE)
{
  I64 jit,aot;
  U8 *prelude="",*project;
  if (!FileWrite("B:/Slots.HC",frame_call_source,StrLen(frame_call_source)))
    return;
  ExeFile2("B:/Slots.HC");
  jit=SlotChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/Slots.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Slots.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Slots.PRJ","B:/Slots","B:/Slots.BIN.Z") ||
      !Load("B:/Slots.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Slots");
  aot=SlotChecks(HTT_EXPORT_SYS_SYM);
  "Call frame %X %X DONE\n",jit,aot;
}
