// Terry A. Davis's Compiler/PrsVar.HC and Compiler/PrsExp.HC run generated
// code during parsing. The code can inspect the live declarations above Call.
I64 init_bits;
CCmpCtrl *init_cc;

U8 *InitPath(I64 mode)
{
  switch (mode) {
    case 1: case 33: return "PrsVarInit PrsVarInit2 PrsGlblInit PrsGlblVarLst";
    case 2: case 3: return "PrsVarInit PrsVarInit2 PrsVarInit2 PrsGlblInit PrsGlblVarLst";
    case 4: case 5:
      return "PrsVarInit PrsVarInit2 PrsVarInit PrsVarInit2 PrsGlblInit PrsGlblVarLst";
    case 6: return "LexExpressionI64 PrsArrayDims PrsType PrsGlblVarLst";
    case 7: return "PrsVarInit PrsVarInit2 PrsStaticInit PrsVarLst PrsStmt PrsStmt PrsFun PrsGlblVarLst";
    case 8: case 30: return "PrsVarLst PrsFunJoin PrsFun PrsGlblVarLst";
    case 9: return "LexExpression PrsVarLst PrsClass";
    case 10: return "LexExpressionI64 PrsArrayDims PrsType PrsVarLst PrsClass";
    case 11: case 29: return "LexExpressionI64 PrsSwitch";
    case 12: case 13: return "LexExpression Lex";
    case 14: return "PrsGlblVarLst";
    case 15: return "LexExpressionI64 PrsArrayDims PrsType PrsVarLst PrsStmt PrsStmt PrsFun PrsGlblVarLst";
    case 16: return "LexExpression";
    case 17: return "LexExpressionI64";
    case 18: return "LexExpressionF64";
    case 19: return "PrsArrayDims PrsType PrsGlblVarLst";
    case 20: case 34: return "PrsVarLst PrsClass";
    case 21: return "LexExpression PrsVarLst PrsVarLst PrsClass";
    case 22: return "PrsVarLst PrsFunJoin PrsType PrsGlblVarLst";
    case 23: case 24: return "PrsVarInit PrsVarInit2 PrsVarInit2 PrsVarInit2 PrsGlblInit PrsGlblVarLst";
    case 25: return "PrsUnaryTerm ";
    case 26: return "PrsUnaryModifier ";
    case 27: return "PrsSizeOf PrsUnaryTerm ";
    case 28: return "PrsOffsetOf PrsUnaryTerm ";
    case 31: return "";
    case 32: return "PrsFunCall PrsUnaryTerm ";
    case 35: return "PrsExpression2 PrsExpression PrsVarLst PrsStmt PrsStmt PrsFun PrsGlblVarLst";
    case 36: return "PrsStmt PrsFun PrsGlblVarLst";
    case 37: return "PrsExpression2 PrsExpression LexExpression2Bin";
    case 38: return "PrsExpression2 PrsExpression LexExpression2Bin IsLexExpression2Bin";
  }
  return NULL;
}

Bool InitSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

I64 InitTrail(I64 mode)
{
  U8 path[384],name[32],*pc[20],*code;
  I64 i,*bp=GetRBP,*axis=NULL;
  CCmpCtrl *cc=Fs->last_cc;
  Bool direct=16<=mode<=18 || mode>=37;
  if (direct) cc=init_cc;
  for (i=0;i<20;i++) pc[i]=Caller(i);

  *path=0;
  if (mode==14 || mode==19 || mode==20 || 25<=mode<=28 || 30<=mode<=32 || mode>=34)
    StrCpy(path,"ExeCmdLine PrsStreamBlk Lex ");
  CatPrint(path,InitPath(mode));
  if (25<=mode<=28 || mode==31 || mode==32) {
    CatPrint(path,"PrsExpression2 PrsExpression LexExpression2Bin ");
    CatPrint(path,InitPath(1));
  }
  if (!direct) {
    if (mode!=12 && mode!=13) CatPrint(path," PrsStmt LexStmt2Bin ExeCmdLine");
    CatPrint(path," ExePutS");
  }
  if (!InitSite(pc[0],"InitTrail") || bp[1]!=pc[1]) return 7;
  for (i=2;*path;i++) {
    StrFirstRem(path," ",name);
    bp=*bp;
    if (i>=19 || !ChkPtr(bp) || bp[1]!=pc[i] || !InitSite(pc[i],name)) return 7;
    if (i==2) {
      code=bp[2];
      if (!code || pc[1]<code || pc[1]-code>128) return 7;
    } else if (bp[2]!=cc) return 7;
    if (i==3 && (mode<=5 || mode==7 || mode==23 || mode==24 || mode==33)) {
      if (!bp[3] || !bp[4] || bp[5] || !bp[7] || bp[9]!=2) return 7;
    }
    // PrsVarLst receives PRS1_FUN_ARG for either kind of function.
    if (i==3 && (mode==8 || mode==22) && (!bp[3] || bp[4]!=0x200 || bp[5])) return 7;
    if (i==4 && (mode==6 || mode==10 || mode==15)) {
      axis=bp[4];
      if (!axis) return 7;
    }
    if (i==5 && axis && (bp[9]!=axis || bp[10])) return 7;
  }
  if (!InitSite(pc[i],"InitCheck")) return 7;
  if (direct) {
    bp=*bp;
    if (!ChkPtr(bp) || bp[1]!=pc[i] || bp[2]!=cc) return 7;
  }
  try {
    throw('Init',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && InitSite(Fs->except_callers[0],"InitTrail"))
      init_bits|=1<<(mode-1);
  }
  return 7;
}

U0 InitCheck()
{
  CCmpCtrl *outer=Fs->last_cc;
  I64 bad=0;
  U8 *code=NULL;
  init_bits=0;
  ExePutS("I64 init_one=InitTrail(1);");
  ExePutS("I64 init_pair[2]={InitTrail(2),InitTrail(3)};");
  ExePutS("class CInitOne {I64 x,y;}; CInitOne init_xy={InitTrail(4),InitTrail(5)};");
  ExePutS("I64 init_dim[InitTrail(6)];");
  ExePutS("I64 InitStatic(){static I64 a=InitTrail(7); return a;}");
  ExePutS("I64 InitDefault(I64 a=InitTrail(8)){return a;}");
  ExePutS("class CInitMeta {I64 a min InitTrail(9);};");
  ExePutS("class CInitDim {I64 a[InitTrail(10)];};");
  ExePutS("switch (7) {case InitTrail(11):break;}");
  ExePutS("#if InitTrail(12)\n1;\n#endif\n");
  ExePutS("#assert InitTrail(13)\n1;");
  ExePutS("I64 init_block=#exe {InitTrail(14);StreamPrint(\"1\");};");
  ExePutS("I64 InitDim(){I64 a[InitTrail(15)];return sizeof(a);}");
  init_cc=CmpCtrlNew(StrNew("InitTrail(16);"));
  Lex(init_cc);
  if (LexExpression(init_cc)!=7) bad++;
  CmpCtrlDel(init_cc);
  init_cc=CmpCtrlNew(StrNew("InitTrail(17);"));
  Lex(init_cc);
  if (LexExpressionI64(init_cc)!=7) bad++;
  CmpCtrlDel(init_cc);
  init_cc=CmpCtrlNew(StrNew("InitTrail(18);"));
  Lex(init_cc);
  if (LexExpressionF64(init_cc)!=7.0) bad++;
  CmpCtrlDel(init_cc);
  ExePutS("I64 init_arr[#exe {InitTrail(19); StreamPrint(\"2\");}];");
  ExePutS("class CInitData {I64 #exe {InitTrail(20); StreamPrint(\"field\");};};");
  ExePutS("class CInitUnion {union {I64 field min InitTrail(21);};};");
  ExePutS("I64 (*init_ptr)(I64 x=InitTrail(22));");
  ExePutS("I64 init_grid[2][1]={{InitTrail(23)},{InitTrail(24)}};");
  ExePutS("I64 init_pre= - #exe {InitTrail(25);StreamPrint(\"1\");};");
  ExePutS("I64 init_cast=1(#exe {InitTrail(26);StreamPrint(\"I64\");});");
  ExePutS("I64 init_size=sizeof(I64 #exe {InitTrail(27);});");
  ExePutS("I64 init_off=offset(CInitOne. #exe {InitTrail(28);StreamPrint(\"x\");});");
  ExePutS("switch (3) {case 2...InitTrail(29): break;}");
  ExePutS("I64 InitDecl(I64 #exe {InitTrail(30); StreamPrint(\"a\");}) {return a;}");
  ExePutS("I64 init_expr=1+#exe {InitTrail(31);StreamPrint(\"3\");};");
  ExePutS("I64 init_sum=InitTrail(#exe {InitTrail(32);StreamPrint(\"33\");});");
  ExePutS("class CInitMeta2 {I64 a min #exe {InitTrail(34);StreamPrint(\"1\");};};");
  ExePutS("I64 InitLocal() {I64 j=2+#exe {InitTrail(35);StreamPrint(\"3\");};return j;}");
  ExePutS("I64 InitVar(I64 i,...) {#exe {InitTrail(36);};return i+argc+argv;}");
  init_cc=CmpCtrlNew(StrNew("1+#exe {InitTrail(37);}3;"));
  Lex(init_cc);
  code=LexExpression2Bin(init_cc);
  if (!code || Call(code)!=4) bad++;
  Free(code);
  CmpCtrlDel(init_cc);
  init_cc=CmpCtrlNew(StrNew("2+#exe {InitTrail(38);}5;"));
  Lex(init_cc);
  code=NULL;
  if (!IsLexExpression2Bin(init_cc,&code) || Call(code)!=7) bad++;
  Free(code);
  CmpCtrlDel(init_cc);
  if (!bad && Fs->last_cc==outer) init_bits|=1<<38;
  "Initializer callers %X DONE\n",init_bits;
}
InitCheck;
