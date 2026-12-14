// Check local addresses as used by Terry A. Davis's PrsSwitch and PrsAsmInst.
U8 *queue_frame_source=
    "class CFSlot {I64 guard,value;};\n"
    "U0 FieldWrite(I64 *p,I64 n) {*p=n+3;}\n"
    "public I64 FrameField(I64 noreg seed)\n"
    "{\n"
    "  CFSlot slot;\n"
    "  I64 keep=seed*2;\n"
    "  slot.guard=37;\n"
    "  FieldWrite(&slot.value,seed);\n"
    "  if (slot.guard!=37) return -1;\n"
    "  return keep+slot.value;\n"
    "}\n"
    "public I64 FrameQueue(I64 noreg seed)\n"
    "{\n"
    "  CQue slot,a,b;\n"
    "  I64 keep=seed*2;\n"
    "  QueInit(&slot);\n"
    "  QueIns(&a,&slot);\n"
    "  QueInsRev(&b,&slot);\n"
    "  if (slot.next!=&a || slot.last!=&b || a.next!=&b || b.last!=&a) return -1;\n"
    "  QueRem(&a);\n"
    "  QueRem(&b);\n"
    "  if (slot.next!=&slot || slot.last!=&slot) return -1;\n"
    "  return keep+seed+3;\n"
    "}\n"
    "public I64 FrameSwap(I64 noreg seed)\n"
    "{\n"
    "  I64 keep=seed*2,slot=0x123456789ABCDEF0,b=0;\n"
    "  SwapU8(&slot,&b);\n"
    "  if (b!=0xF0) return -1;\n"
    "  SwapU16(&slot,&b);\n"
    "  if (b!=0xDE00 || slot!=0x123456789ABC00F0) return -1;\n"
    "  SwapU32(&slot,&b);\n"
    "  if (b!=0x9ABC00F0) return -1;\n"
    "  SwapI64(&slot,&b);\n"
    "  if (b!=0x123456780000DE00 || slot!=0x9ABC00F0) return -1;\n"
    "  return keep+seed+3;\n"
    "}\n";

I64 QueueFrameCheck(U8 *name,I64 kind)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  CHashFun *fun;
  CMemberLst *keep,*slot;
  I64 (*f)(I64 seed);
  I64 bits=0;
  if (!sym || !(f=HashVal(sym))) return 0;
  if (f(13)==42 && !f(-1)) bits|=1;
  if (kind==HTT_FUN) {
    fun=sym;
    keep=MemberFind("keep",fun);
    slot=MemberFind("slot",fun);
    if (keep && keep->reg>=0 && keep->reg<16 &&
        fun->used_reg_mask&(1<<keep->reg)) bits|=2;
    if (slot && (slot->reg<0 || slot->reg>=16)) bits|=4;
  }
  return bits;
}

I64 QueueFrameChecks(I64 kind)
{
  return QueueFrameCheck("FrameField",kind) | QueueFrameCheck("FrameQueue",kind)<<4 |
         QueueFrameCheck("FrameSwap",kind)<<8;
}

U0 QueueFrameProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/QFrame.HC",queue_frame_source,StrLen(queue_frame_source))) return;
  ExeFile2("B:/QFrame.HC");
  jit=QueueFrameChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/QFrame.HC\"\n",prelude);
  Bool ok=FileWrite("B:/QFrame.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/QFrame.PRJ","B:/QFrame","B:/QFrame.BIN.Z") ||
      !Load("B:/QFrame.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/QFrame");
  "Queue frame %X %X DONE\n",jit,QueueFrameChecks(HTT_EXPORT_SYS_SYM);
}
