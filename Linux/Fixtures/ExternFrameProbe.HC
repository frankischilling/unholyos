// Terry A. Davis's Compiler/PrsStmt.HC keeps the first extern's flags.
// Test a caller compiled on each side of the definition.
U8 *ef_source=
    "noargpop extern I64 EFCaller(I64 x);\n"
    "extern I64 EFFixed(I64 x);\n"
    "argpop extern I64 EFSpread(I64 x,...);\n"
    "public I64 EFBefore()\n"
    "{\n"
    "  I64 noreg start,noreg finish,noreg val,noreg bits=0;\n"
    "  asm { MOV U64 &start[RBP],RSP }\n"
    "  val=EFCaller(40);\n"
    "  asm { MOV U64 &finish[RBP],RSP MOV RSP,U64 &start[RBP] }\n"
    "  if (val==42 && start==finish) bits|=1;\n"
    "  val=EFFixed(39);\n"
    "  asm { MOV U64 &finish[RBP],RSP MOV RSP,U64 &start[RBP] }\n"
    "  if (val==42 && start==finish) bits|=2;\n"
    "  return bits;\n"
    "}\n"
    "extern I64 EFCaller(I64 x);\n"
    "public I64 EFCaller(I64 x) {return x+2;}\n"
    "public noargpop I64 EFFixed(I64 x) {return x+3;}\n"
    "public I64 EFSpread(I64 x,...)\n"
    "{\n"
    "  asm {\n"
    "    MOV RAX,U64 16[RBP]\n"
    "    MOV RDX,U64 24[RBP]\n"
    "    ADD RAX,RDX\n"
    "    LEAVE\n"
    "    POP RCX\n"
    "    LEA RSP,16[RSP+RDX*8]\n"
    "    PUSH RCX\n"
    "    RET\n"
    "  }\n"
    "  return 0;\n"
    "}\n"
    "argpop I64 (*ef_ptr)(I64,...);\n"
    "public I64 EFAfter()\n"
    "{\n"
    "  I64 noreg start,noreg finish,noreg val,noreg bits=0;\n"
    "  ef_ptr=&EFSpread;\n"
    "  asm { MOV U64 &start[RBP],RSP }\n"
    "  val=EFSpread(39,1,2,3);\n"
    "  asm { MOV U64 &finish[RBP],RSP MOV RSP,U64 &start[RBP] }\n"
    "  if (val==42 && start==finish) bits|=1;\n"
    "  val=ef_ptr(42);\n"
    "  asm { MOV U64 &finish[RBP],RSP MOV RSP,U64 &start[RBP] }\n"
    "  if (val==42 && start==finish) bits|=2;\n"
    "  return bits;\n"
    "}\n"
    "public I64 EFSize(...) {return sizeof(argc)*10000+sizeof(argv);}\n";

I64 EFRun(U8 *name,I64 kind)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,kind);
  I64 (*call)();
  if (!sym) return 0;
  call=HashVal(sym);
  return call();
}

I64 EFChecks(I64 kind)
{
  I64 bits=EFRun("EFBefore",kind)|EFRun("EFAfter",kind)<<2;
  CHashSrcSym *sym=HashFind("EFSize",Fs->hash_table,kind);
  I64 (*size)(...);
  if (sym && (size=HashVal(sym)) && size(11,22)==1016) bits|=16;
  return bits;
}

I64 EFMembers()
{
  CHashFun *f=HashFind("EFCaller",Fs->hash_table,HTT_FUN);
  CMemberLst *a,*v;
  I64 bits=0;
  if (f && Bt(&f->flags,Ff_NOARGPOP)) bits|=1;
  f=HashFind("EFFixed",Fs->hash_table,HTT_FUN);
  if (f && Bt(&f->flags,Ff_RET1) && !Bt(&f->flags,Ff_NOARGPOP)) bits|=2;
  f=HashFind("EFSpread",Fs->hash_table,HTT_FUN);
  if (f && Bt(&f->flags,Ff_ARGPOP) && Bt(&f->flags,Ff_DOT_DOT_DOT)) bits|=4;
  if (!f || !(a=MemberFind("argc",f)) || !(v=MemberFind("argv",f))) return bits;
  if (!a->dim.cnt && !a->dim.total_cnt && !a->dim.next && a->size==8 &&
      a->offset==24 && a->flags&MLF_DOT_DOT_DOT) bits|=8;
  if (!v->dim.cnt && v->dim.total_cnt==127 && v->dim.next &&
      v->dim.next->cnt==127 && v->dim.next->total_cnt==1 &&
      v->size==8 && v->offset==32 && v->flags&MLF_DOT_DOT_DOT) bits|=16;
  return bits;
}

U0 ExternFrameProbe(Bool reference_headers=FALSE)
{
  U8 *prelude="",*project;
  I64 jit,aot,flags;
  if (!FileWrite("B:/EF.HC",ef_source,StrLen(ef_source))) return;
  ExeFile2("B:/EF.HC");
  flags=EFMembers;
  jit=EFChecks(HTT_FUN);
  if (reference_headers) prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/EF.HC\"\n",prelude);
  Bool ok=FileWrite("B:/EF.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/EF.PRJ","B:/EF","B:/EF.BIN.Z") ||
      !Load("B:/EF.BIN.Z",LDF_SILENT)) return;
  aot=EFChecks(HTT_EXPORT_SYS_SYM);
  "Extern frames %X %X %X DONE\n",jit,aot,flags;
}
