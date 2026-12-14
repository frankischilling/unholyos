// Exercise Terry A. Davis's OptPass012.HC segment loads and the
// assignment chains in Compiler/Lex.HC and Kernel/KTask.HC.
U8 *gs_source=
    "I64 gs_words[3]={1,2,33};\n"
    "public I64 GSGlobal(I64 reg RSI *p)\n"
    "{\n"
    "  SetRAX(42);\n"
    "  p[1]=p[2]=\n"
    "    p[3]=gs_words[2];\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 GSHash(I64 reg RSI *p)\n"
    "{\n"
    "  p[1]=p[2]=\n"
    "    p[3]=p[4]=Fs->hash_table;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 GSCpu(I64 reg RSI *p)\n"
    "{\n"
    "  p[1]=p[2]=\n"
    "    Gs->seth_task;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 GSAddr(I64 reg RSI *p)\n"
    "{\n"
    "  p[1]=p[2]=\n"
    "    (&p[4])(U8 *)-16;\n"
    "  return GetRAX;\n"
    "}\n"
    "public I64 GSFlags(I64 noreg *p)\n"
    "{\n"
    "  STC\n"
    "  p[1]=Fs;\n"
    "  return GetRFlags&0x8C1;\n"
    "}\n"
    "public I64 GSField(I64 noreg *p)\n"
    "{\n"
    "  STC\n"
    "  p[1]=Fs->task_signature;\n"
    "  return GetRFlags&0x8C1;\n"
    "}\n"
    "public I64 GSNumber(I64 noreg *p)\n"
    "{\n"
    "  STC\n"
    "  p[1]=Gs->num;\n"
    "  return GetRFlags&0x8C1;\n"
    "}\n";

I64 GSCheck(U8 *name,I64 mask,I64 first,I64 value,I64 result,I64 count)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,mask);
  CDbgInfo *map;
  I64 i,p[6],bits=0,(*f)(I64 *p);
  if (!sym || !(f=HashVal(sym)) || !(map=sym->dbg_info) ||
      map->min_line!=first || map->max_line<first+4) return 0;
  if (count<0) {
    count=-count;
    value=result=&p[2];
  }
  for (i=0;i<6;i++) p[i]=-1;
  if (f(p)==result) bits|=1;
  for (i=1;i<=count;i++)
    if (p[i]!=value) return bits;
  if (p[0]==-1 && p[count+1]==-1) bits|=2;
  for (i=2;i<=4;i++)
    if (map->body[i]) bits|=1<<i;
  return bits;
}

I64 GSChecks(I64 mask)
{
  return GSCheck("GSGlobal",mask,2,33,42,3) |
         GSCheck("GSHash",mask,9,Fs->hash_table,Fs->hash_table,4)<<8 |
         GSCheck("GSCpu",mask,15,Gs->seth_task,Gs->seth_task,2)<<16 |
         GSCheck("GSAddr",mask,21,0,0,-2)<<24 |
         GSCheck("GSFlags",mask,27,Fs,0x40,1)<<32 |
         GSCheck("GSField",mask,33,Fs->task_signature,0x40,1)<<40 |
         GSCheck("GSNumber",mask,39,Gs->num,0x40,1)<<48;
}

U0 SegmentStoreProbe(Bool reference_headers=FALSE)
{
  I64 jit;
  U8 *project,*prelude="";
  if (!FileWrite("B:/GS.HC",gs_source,StrLen(gs_source))) return;
  ExeFile2("B:/GS.HC");
  jit=GSChecks(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/GS.HC\"\n",prelude);
  Bool ok=FileWrite("B:/GS.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/GS.PRJ","B:/GS","B:/GS.BIN.Z") ||
      !Load("B:/GS.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/GS");
  "Segment stores %X %X DONE\n",jit,GSChecks(HTT_EXPORT_SYS_SYM);
}
