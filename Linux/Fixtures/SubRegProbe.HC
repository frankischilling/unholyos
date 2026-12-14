// Terry A. Davis's PrsSwitch shares start code between case entries.
// Cross a real call in each prefix and keep both locals live to the end.
U8 *sub_reg_source=
    "public I64 GroupMix(I64 x) {return x*2+3;}\n"
    "public I64 GroupShared(I64 noreg tag,I64 noreg seed)\n"
    "{\n"
    "  I64 acc=seed,mark=0;\n"
    "  switch (tag) {\n"
    "    case 0: acc+=4;\n"
    "    start:\n"
    "      start:\n"
    "        acc=acc+GroupMix(acc);\n"
    "        mark++;\n"
    "        case 1: acc+=10; break;\n"
    "        start:\n"
    "          acc=acc+GroupMix(acc);\n"
    "          mark+=2;\n"
    "          case 2: acc+=100; break;\n"
    "          default: acc+=1000; break;\n"
    "        end:\n"
    "        acc+=20; break;\n"
    "      end:\n"
    "      acc+=30; break;\n"
    "    end:\n"
    "    break;\n"
    "  }\n"
    "  return acc+mark*10000;\n"
    "}\n"
    "public I64 GroupExit(I64 noreg tag)\n"
    "{\n"
    "  I64 reg R15 local=21;\n"
    "  I64 noreg pad=0;\n"
    "  switch (tag) {\n"
    "    start:\n"
    "      if (tag) return local;\n"
    "      case 0: case 1: pad=local+1; break;\n"
    "    end:\n"
    "    break;\n"
    "  }\n"
    "  return pad;\n"
    "}\n"
    "public I64 GroupCaller(I64 noreg tag)\n"
    "{\n"
    "  I64 reg R15 keep=20;\n"
    "  I64 noreg value=GroupExit(tag);\n"
    "  return value+keep;\n"
    "}\n"
    "public I64 SwHigh(I64 reg R13 x)\n"
    "{\n"
    "  SetRAX(83);\n"
    "  switch (x) {\n"
    "    case 0...127: return GetRAX;\n"
    "    default: return GetRAX+1;\n"
    "  }\n"
    "}\n"
    "public I64 SwStack(I64 noreg x)\n"
    "{\n"
    "  SetRAX(84);\n"
    "  switch (x) {\n"
    "    case 0: return GetRAX;\n"
    "    default: return GetRAX+1;\n"
    "  }\n"
    "}\n"
    "public I64 SwTwelve(I64 reg R12 x)\n"
    "{\n"
    "  SetRAX(85);\n"
    "  switch [x] {\n"
    "    case 0: return GetRAX;\n"
    "    case 1: return GetRAX+1;\n"
    "  }\n"
    "}\n";

I64 GroupDispatch(I64 kind)
{
  I64 (*f)(I64 tag);
  I64 bits=0;
  U8 *base,*p;
  CHashSrcSym *sym=HashFind("GroupExit",Fs->hash_table,kind);
  if (!sym || !(base=HashVal(sym))) return 0;
  if (!(sym=HashFind("GroupCaller",Fs->hash_table,kind))) return 0;
  f=HashVal(sym);
  if (f(0)==42) bits|=1;
  // An early return from start skips its RET. The first register pop
  // sees the address after the shared block's CALL.
  p=f(1)-21;
  if (p>=base+5 && p<base+512 && p[-5]==0xE8) bits|=2;
  if (!(sym=HashFind("SwHigh",Fs->hash_table,kind))) return bits;
  f=HashVal(sym);
  if (f(0)==83 && f(127)==83 && f(128)==84 && f(-1)==84) bits|=4;
  if (!(sym=HashFind("SwStack",Fs->hash_table,kind))) return bits;
  f=HashVal(sym);
  if (f(0)==84 && f(1)==85) bits|=8;
  if (!(sym=HashFind("SwTwelve",Fs->hash_table,kind))) return bits;
  f=HashVal(sym);
  if (f(0)==85 && f(1)==86) bits|=16;
  return bits;
}

I64 GroupCheck(I64 kind)
{
  CHashSrcSym *sym=HashFind("GroupShared",Fs->hash_table,kind);
  CHashFun *fun;
  CMemberLst *acc,*mark;
  CDbgInfo *map;
  I64 (*f)(I64 tag,I64 seed);
  I64 bits=0;
  if (!sym || !(f=HashVal(sym))) return 0;
  if (f(0,5)==10070) bits|=1;
  if (f(1,5)==10058) bits|=2;
  if (f(2,5)==30207) bits|=4;
  if (f(-1,5)==31107) bits|=8;
  if (f(3,-1)==31053) bits|=16;
  map=sym->dbg_info;
  if (map && map->min_line==2 && map->max_line>=8 &&
      map->body[8-map->min_line]) bits|=32;
  if (kind==HTT_FUN) {
    fun=sym;
    acc=MemberFind("acc",fun);
    mark=MemberFind("mark",fun);
    if (acc && acc->reg>=0 && acc->reg<16 &&
        fun->used_reg_mask&(1<<acc->reg)) bits|=64;
    if (mark && mark->reg>=0 && mark->reg<16 &&
        fun->used_reg_mask&(1<<mark->reg)) bits|=128;
  }
  return bits;
}

// BackC.HC uses REX.B for a byte-table base and REX.X for a scaled
// index. Check both signed and unsigned forms, plus absolute addresses.
I64 group_pad[5]={1,48,96,11000,22000};
U8 group_op[4]={0xBE,0xB6,0xBF,0xB7};

I64 GroupTables(I64 kind)
{
  I64 i,j,bits=0;
  I64 (*f)(I64 x);
  U8 name[16],*p;
  CHashSrcSym *sym;
  for (i=0;i<5;i++) {
    StrPrint(name,"SwIndex%d",i);
    if (!(sym=HashFind(name,Fs->hash_table,kind))) return bits;
    f=HashVal(sym);
    if (!f || f(0)!=11 || f(1)!=22 || f(2)!=33 || f(3)!=22) return bits;
    bits|=1<<i;
    p=f;
    for (j=15;j<96;j++)
      if (p[j]==0xFF && p[j+1]==0xE3) {
        p+=j;
        if (i<2 && p[-14]==0x49 && p[-13]==0x0F &&
            p[-12]==group_op[i] && p[-11]==0x9D ||
            2<=i<4 && p[-15]==0x4A && p[-14]==0x0F &&
            p[-13]==group_op[i] && p[-12]==0x1C && p[-11]==0x6D ||
            i==4 && p[-8]==0x42 && p[-7]==0x8B &&
            p[-6]==0x1C && p[-5]==0xAD) bits|=1<<(5+i);
        break;
      }
  }
  return bits;
}

U0 SubRegProbe(Bool reference_headers=FALSE)
{
  I64 i,jit,dispatch,tables;
  U8 *project,*prelude="",*body=StrNew(sub_reg_source),*next;
  for (i=0;i<5;i++) {
    next=MStrPrint("%spublic I64 SwIndex%d(I64 reg R13 x)\n"
                   "{\n"
                   "  switch (x) {\n"
                   "    case 0: asm { DU8 %d DUP (0x90); }\n"
                   "            asm { DU8 %d DUP (0x90); }\n"
                   "            asm { DU8 %d DUP (0x90); } return 11;\n"
                   "    case 2: return 33;\n"
                   "    default: return 22;\n"
                   "  }\n"
                   "}\n",body,i,group_pad[i],group_pad[i],group_pad[i]);
    Free(body);
    body=next;
  }
  Bool ok=FileWrite("B:/Group.HC",body,StrLen(body))>0;
  Free(body);
  if (!ok) return;
  ExeFile2("B:/Group.HC");
  jit=GroupCheck(HTT_FUN);
  dispatch=GroupDispatch(HTT_FUN);
  tables=GroupTables(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n"
            "#include \"::/Compiler/CompilerA.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
            "#include \"::/Kernel/KernelB.HH\"\n"
            "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n";
  project=MStrPrint("%s#include \"B:/Group.HC\"\n",prelude);
  ok=FileWrite("B:/Group.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/Group.PRJ","B:/Group","B:/Group.BIN.Z") ||
      !Load("B:/Group.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/Group");
  "Switch registers %X %X %X %X %X %X DONE\n",jit,GroupCheck(HTT_EXPORT_SYS_SYM),
      dispatch,GroupDispatch(HTT_EXPORT_SYS_SYM),tables,GroupTables(HTT_EXPORT_SYS_SYM);
}
