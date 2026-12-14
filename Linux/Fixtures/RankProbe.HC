// Equal scores exercise Terry A. Davis's OptMVCompare and QSort2b.
U8 *rank_source=
    "public I64 RnSix(I64 a,I64 b,I64 c,I64 d,I64 e,I64 f)\n"
    "{\n"
    "  return a+b+c+d+e+f;\n"
    "}\n"
    "public I64 RnNine(I64 a,I64 b,I64 c,I64 d,I64 e,I64 f,I64 g,I64 h,I64 i)\n"
    "{\n"
    "  return a+b+c+d+e+f+g+h+i;\n"
    "}\n"
    "public I64 RnMixed(I64 a,U8 *b,I64 c,U8 *d,I64 e,U8 *f,I64 g,U8 *h)\n"
    "{\n"
    "  return a+*b+c+*d+e+*f+g+*h;\n"
    "}\n"
    "public I64 RnCold(I64 a,I64 b,I64 c,I64 d,I64 e,I64 f)\n"
    "{\n"
    "  return a+b+d+e+f;\n"
    "}\n";

I64 RnRegs(U8 *name)
{
  CHashFun *fun=HashFind(name,Fs->hash_table,HTT_FUN);
  CMemberLst *m;
  I64 regs=0;
  if (!fun) return -1;
  for (m=fun->member_lst_and_root;m;m=m->next) {
    regs<<=4;
    if (m->reg>=0 && m->reg<16 && fun->used_reg_mask&(1<<m->reg))
      regs|=m->reg;
  }
  return regs;
}

I64 RnCalls(I64 kind)
{
  I64 (*six)(I64,I64,I64,I64,I64,I64);
  I64 (*nine)(I64,I64,I64,I64,I64,I64,I64,I64,I64);
  I64 (*mixed)(I64,U8 *,I64,U8 *,I64,U8 *,I64,U8 *);
  I64 bits=0;
  six=HashVal(HashFind("RnSix",Fs->hash_table,kind));
  if (six && six(1,2,3,4,5,6)==21) bits|=1;
  nine=HashVal(HashFind("RnNine",Fs->hash_table,kind));
  if (nine && nine(1,2,3,4,5,6,7,8,9)==45) bits|=2;
  mixed=HashVal(HashFind("RnMixed",Fs->hash_table,kind));
  if (mixed && mixed(1,"A",3,"B",5,"C",7,"D")==282) bits|=4;
  six=HashVal(HashFind("RnCold",Fs->hash_table,kind));
  if (six && six(1,2,3,4,5,6)==18) bits|=8;
  return bits;
}

U0 RankProbe(Bool reference_headers=FALSE)
{
  I64 jit,six,nine,mixed,cold;
  U8 *project,*prelude="";
  if (!FileWrite("B:/Rn.HC",rank_source,StrLen(rank_source))) return;
  ExeFile2("B:/Rn.HC");
  jit=RnCalls(HTT_FUN);
  six=RnRegs("RnSix");
  nine=RnRegs("RnNine");
  mixed=RnRegs("RnMixed");
  cold=RnRegs("RnCold");
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/Rn.HC\"\n",prelude);
  Bool ok=FileWrite("B:/Rn.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Rn.PRJ","B:/Rn","B:/Rn.BIN.Z") ||
      !Load("B:/Rn.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Rn");
  "Rank %X %X %X %X %X %X DONE\n",six,nine,mixed,cold,jit,RnCalls(HTT_EXPORT_SYS_SYM);
}
