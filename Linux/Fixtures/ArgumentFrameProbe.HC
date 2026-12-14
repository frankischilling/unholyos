// Argument forms used by Terry A. Davis's AOTStoreCodeU32/U64 and StreamExePrint.
U8 *argument_frame_source=
    "public I64 AfWord(U32 slot)\n"
    "{\n"
    "  I64 i=0,keep=slot*2;\n"
    "  slot.u8[i++]+=3;\n"
    "  slot.u8[i++]=1;\n"
    "  if (i!=2) return -1;\n"
    "  return keep+slot-256;\n"
    "}\n"
    "public I64 AfWide(U64 slot)\n"
    "{\n"
    "  I64 i=7,keep=slot*2;\n"
    "  slot.u8[i]=3;\n"
    "  return keep+slot.u8[i]+slot.u8[i-7];\n"
    "}\n"
    "public I64 AfSum(I64 base,...)\n"
    "{\n"
    "  I64 i,keep=base;\n"
    "  for (i=0;i<argc;i++) keep+=argv[i];\n"
    "  return keep+argc;\n"
    "}\n"
    "I64 AfRead(I64 n,I64 *args)\n"
    "{\n"
    "  if (!n) return 0;\n"
    "  return args[n-1];\n"
    "}\n"
    "public I64 AfForward(I64 base,...)\n"
    "{\n"
    "  I64 keep=AfRead(argc,argv);\n"
    "  return keep+base+argc;\n"
    "}\n"
    "public I64 AfTemp(I64 base,...)\n"
    "{\n"
    "  return (base^5)+AfRead(argc,argv);\n"
    "}\n";

Bool AfReg(CHashFun *fun,U8 *name)
{
  CMemberLst *m=MemberFind(name,fun);
  return m && m->reg>=0 && m->reg<16 && fun->used_reg_mask&(1<<m->reg);
}

I64 AfCheck(U8 *name,I64 kind,I64 mode)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  CHashFun *fun;
  I64 (*word)(I64),(*va)(I64,...);
  I64 bits=0;
  if (!sym) return 0;
  if (mode) {
    va=HashVal(sym);
    if (va && va(42)==42 && va(38,3)==42 &&
        va(30,2,1,9)==42+3*(mode==1)) bits|=1;
  } else {
    word=HashVal(sym);
    if (word && word(13)==42 && word(0)==3) bits|=1;
  }
  if (kind==HTT_FUN) {
    fun=sym;
    if (AfReg(fun,"keep")) bits|=2;
    if (mode) {
      if (AfReg(fun,"base") && AfReg(fun,"argc")) bits|=4;
      if (MemberFind("argv",fun) && !AfReg(fun,"argv")) bits|=8;
    } else {
      if (AfReg(fun,"i")) bits|=4;
      if (MemberFind("slot",fun) && !AfReg(fun,"slot")) bits|=8;
    }
  }
  return bits;
}

I64 AfChecks(I64 kind)
{
  CHashSrcSym *sym=HashFind("AfTemp",Fs->hash_table,kind);
  CHashFun *fun;
  I64 (*va)(I64,...);
  I64 bits=AfCheck("AfWord",kind,0) | AfCheck("AfWide",kind,0)<<4 |
           AfCheck("AfSum",kind,1)<<8 | AfCheck("AfForward",kind,2)<<12;
  if (sym && (va=HashVal(sym))) {
    if (va(13)==8 && va(13,34)==42 && va(5,1,2,42)==42) bits|=0x10000;
    if (kind==HTT_FUN) {
      fun=sym;
      if (fun->used_reg_mask&fun->clobbered_reg_mask&0x200) bits|=0x20000;
    }
  }
  return bits;
}

U0 ArgumentFrameProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Af.HC",argument_frame_source,StrLen(argument_frame_source))) return;
  ExeFile2("B:/Af.HC");
  jit=AfChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/Af.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Af.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Af.PRJ","B:/Af","B:/Af.BIN.Z") ||
      !Load("B:/Af.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Af");
  "Argument frame %X %X DONE\n",jit,AfChecks(HTT_EXPORT_SYS_SYM);
}
