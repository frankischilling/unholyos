// Terry A. Davis's Compiler/PrsStmt.HC binds each label at the current
// token. Split the delimiters so an early or late Lex changes the mask.
U8 *switch_lines_code=
    "public I64 SwPad(I64 x) {return x;}\n"
    "public I64 SwLines(I64 x)\n"
    "{\n"
    "  I64 y=0;\n"
    "  switch (\n"
    "    x\n"
    "  )\n"
    "  {\n"
    "    case\n"
    "      1:\n"
    "      y++;\n"
    "    start:\n"
    "      y+=2;\n"
    "      case\n"
    "        2:\n"
    "        y+=4;\n"
    "        break;\n"
    "      default\n"
    "        :\n"
    "        y+=8;\n"
    "    end:\n"
    "    y+=16;\n"
    "  }\n"
    "  switch [y&1\n"
    "         ] {\n"
    "    case 0: y+=32; break;\n"
    "    case 1: y+=64; break;\n"
    "  }\n"
    "  return y;\n"
    "}\n"
    "public I64 SwWide(I64 x)\n"
    "{\n"
    "  switch (x) {\n"
    "    case 0...127: return 7;\n"
    "    default: return 8;\n"
    "  }\n"
    "}\n";

I64 SwLineCheck(I64 mask)
{
  CHashSrcSym *sym=HashFind("SwLines",Fs->hash_table,mask);
  CDbgInfo *map;
  I64 (*body)(I64 x);
  I64 i,bits=0;
  if (!sym || !(map=sym->dbg_info) || map->min_line!=2 ||
      map->max_line<29) return 0;
  for (i=5;i<=29;i++)
    if (map->body[i-map->min_line]) bits|=1<<(i-5);
  body=HashVal(sym);
  if (body && body(1)==87 && body(2)==54 && body(-1)==58) bits|=1<<25;
  return bits;
}

// ICSwitch selects signed and unsigned byte and word loads, then an
// absolute dword table. Execute both cases and the out-of-range branch.
U8 sw_ops[5]={0xBE,0xB6,0xBF,0xB7,0x8B};
I64 sw_pad[5]={1,48,96,11000,22000};

I64 SwTableCheck(I64 mask)
{
  I64 i,j,bits=0;
  I64 (*body)(I64 x);
  U8 name[16],*p;
  CHashSrcSym *sym;
  for (i=0;i<5;i++) {
    StrPrint(name,"SwTable%d",i);
    if (!(sym=HashFind(name,Fs->hash_table,mask))) return bits;
    body=HashVal(sym);
    if (!body || body(-3)!=1 || body(-1)!=2 || body(-2)!=3 ||
        body(-4)!=3 || body(0)!=3) return bits;
    bits|=1<<i;
    p=body;
    for (j=14;j<96;j++)
      if (p[j]==0xFF && p[j+1]==0xE3) {
        p+=j;
        if (i<4 && p[-6]==0x81 && p[-5]==0xC3 &&
            p[-12-(i>=2)]==sw_ops[i] && p[-13-(i>=2)]==0x0F ||
            i==4 && p[-7]==0x8B) bits|=1<<(i+5);
        break;
      }
  }
  if (!(sym=HashFind("SwWide",Fs->hash_table,mask))) return bits;
  body=HashVal(sym);
  if (body && body(-1)==8 && body(0)==7 && body(127)==7 && body(128)==8) {
    bits|=1<<10;
    p=body;
    // The range needs an imm32, but the default is within a short JAE.
    for (j=0;j<48;j++,p++)
      if (p[1]==0x81 && p[2]>=0xF8 && p[3]==128 && p[7]==0x73)
        bits|=1<<11;
  }
  return bits;
}

U0 SwitchMapProbe(Bool reference_headers=FALSE)
{
  I64 i,jit,aot,jt,at;
  U8 *prelude="",*project,*part,*src=StrNew(switch_lines_code);
  for (i=0;i<5;i++) {
    part=MStrPrint("%spublic I64 SwTable%d(I64 x)\n"
                   "{\n"
                   "  switch (x) {\n"
                   "    case -3: asm { DU8 %d DUP (0x90); }\n"
                   "             asm { DU8 %d DUP (0x90); }\n"
                   "             asm { DU8 %d DUP (0x90); } return 1;\n"
                   "    case -1: return 2;\n"
                   "    default: return 3;\n"
                   "  }\n"
                   "}\n",src,i,sw_pad[i],sw_pad[i],sw_pad[i]);
    Free(src);
    src=part;
  }
  Bool ok=FileWrite("B:/SwBody.HC",src,StrLen(src))>0;
  Free(src);
  if (!ok) return;
  ExeFile2("B:/SwBody.HC");
  jit=SwLineCheck(HTT_FUN);
  jt=SwTableCheck(HTT_FUN);
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/SwBody.HC\"\n",prelude);
  ok=FileWrite("B:/SwMap.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!ok || Cmp("B:/SwMap.PRJ","B:/SwMap","B:/SwMap.BIN.Z") ||
      !Load("B:/SwMap.BIN.Z",LDF_SILENT)) return;
  MapFileLoad("B:/SwMap");
  aot=SwLineCheck(HTT_EXPORT_SYS_SYM);
  at=SwTableCheck(HTT_EXPORT_SYS_SYM);
  "Switch maps %X %X %X %X DONE\n",jit,aot,jt,at;
}
