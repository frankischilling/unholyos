// Caller order and exit state from Terry A. Davis's Compiler/PrsExp.HC.
// Each tail follows LexExcept, PrsExpression and LexExpression2Bin.
Bool ExpressionCallers(I64 m)
{
  static U8 *tails[32]={
    "ExpressionSite",
    "IsLexExpression2Bin ExpressionSite",
    "LexExpression ExpressionSite",
    "LexExpressionI64 ExpressionSite",
    "LexExpressionF64 ExpressionSite",
    "LexExpressionI64 LexD2I32 ExpressionSite",
    "LexExpressionI64 LexD3I32 ExpressionSite",
    "ExpressionSite",
    "IsLexExpression2Bin ExpressionSite",
    "LexExpressionI64 ExpressionSite",
    "LexExpressionI64 LexD2I32 ExpressionSite",
    "LexExpressionI64 LexD3I32 ExpressionSite",
    "LexExpression Lex ExpressionSite",
    "LexExpression Lex ExpressionSite",
    "LexExpressionI64 PrsArrayDims PrsType PrsGlblVarLst PrsStmt",
    "PrsVarLst PrsFunJoin PrsFun PrsGlblVarLst PrsStmt",
    "LexExpression PrsVarLst PrsClass PrsStmt LexStmt2Bin",
    "PrsVarInit PrsVarInit2 PrsGlblInit PrsGlblVarLst PrsStmt",
    "LexExpressionI64 PrsSwitch PrsStmt LexStmt2Bin ExeCmdLine",
    "IsLexExpression2Bin AsmLexExpression PrsAsmBlk PrsStmt CmpJoin",
    "LexExpressionI64 MenuNewSub MenuNew ExpressionSite",
    "LexExpressionI64 LexD2I32 Code2SpriteElem Code2Sprite ExpressionSite",
    "LexExpressionI64 Code2SpriteElem Code2Sprite ExpressionSite",
    "LexExpressionF64 Code2SpriteElem Code2Sprite ExpressionSite",
    "LexExpressionI64 MenuNewSub MenuNewSub MenuNew ExpressionSite",
    "LexExpressionI64 MenuNewSub MenuNewSub MenuNew ExpressionSite",
    "LexExpressionI64 MenuNewSub MenuNewSub MenuNew MenuPush",
    "LexExpressionI64 PrsDollarCmd ExpressionSite",
    "LexExpression PrsDollarCmd ExpressionSite",
    "LexExpressionI64 PrsDollarCmd ExpressionSite",
    "LexExpressionI64 MenuNewSub ExpressionSite",
    "LexExpressionI64 PrsSwitch PrsStmt LexStmt2Bin ExeCmdLine"
  };
  static U8 *common[3]={"LexExcept","PrsExpression","LexExpression2Bin"};
  U8 *name=tails[m];
  CHash *sym;
  I64 i,offset,n;
  for (i=0;i<8;i++) {
    sym=FunSegFind(Fs->except_callers[i],&offset);
    if (!sym) return FALSE;
    if (i<3) {
      if (StrCmp(sym->str,common[i])) return FALSE;
    } else {
      n=StrLen(sym->str);
      if (!n || StrNCmp(sym->str,name,n)) return FALSE;
      name+=n;
      if (!*name) return TRUE;
      if (*name++!=' ') return FALSE;
    }
  }
  return FALSE;
}

Bool ExpressionSite(I64 m)
{
  static U8 *inputs[16]={"NoSuchX","NoSuchX","NoSuchX","NoSuchX","NoSuchX",
   "(NoSuchX,2)","(1,NoSuchX,3)","1+)","1+)","1+)","(1+,2)","(1,2,3+)",
   "#if NoSuchX\n42;\n#endif\n","#assert NoSuchX\n","0;","Bad(1,NoSuchX);"};
  CD2I32 a;
  CD3I32 b;
  U8 *code=NULL;
  I64 j,token=TK_I64;
  CCmpCtrl *cc;
  Bool noreg caught=FALSE;
  Bool okay;
  CDoc *doc;
  CDocEntry *e;
  j=m;
  if (j>14) j=14;
  if (m==30) j=15;
  cc=CmpCtrlNew(inputs[j],CCF_DONT_FREE_BUF,"Expression.HC");
  try {
    Lex(cc);
    switch (m) {
      case 0: case 7: code=LexExpression2Bin(cc); break;
      case 1: case 8: IsLexExpression2Bin(cc,&code); break;
      case 2: LexExpression(cc); break;
      case 3: case 9: LexExpressionI64(cc); break;
      case 4: LexExpressionF64(cc); break;
      case 5: case 10: LexD2I32(cc,&a); break;
      case 6: case 11: LexD3I32(cc,&b); break;
      case 14: ExePutS2("I64 XArr[NoSuchX];");break;
      case 15: ExePutS2("U0 XArg(I64 x=NoSuchX) {}");break;
      case 16: ExePutS2("class XD { I64 x field NoSuchX; };");break;
      case 17: ExePutS2("I64 XVar=NoSuchX;");break;
      case 18: ExePutS2("switch(1){case NoSuchX:break;}");break;
      case 19: ExePutS2("asm { ALIGN (1+),0x00 }");break;
      case 20: MenuDel(MenuNew("File(1,NoSuchX);"));break;
      case 21: case 22: case 23:
        doc=DocNew;
        if (m==21) DocPrint(doc,"Pt{(1,NoSuchX)};");
        if (m==22) DocPrint(doc,"Thick{NoSuchX};");
        if (m==23) DocPrint(doc,"Rect{(1,2):(2,3),NoSuchX};");
        code=Code2Sprite(doc);break;
      case 24: MenuDel(MenuNew("Top { Sub(1,2,NoSuchX); }"));break;
      case 25: MenuDel(MenuNew("Top { Sub(1,2; }"));break;
      case 26: MenuPush("Top { Sub(1,2,NoSuchX); }");break;
      case 27: case 28: case 29:
        doc=DocNew;
        if (m==27) e=PrsDollarCmd(doc,"FG,NoSuchX");
        if (m==28) e=PrsDollarCmd(doc,"TX,\"bad\",U=NoSuchX");
        if (m==29) e=PrsDollarCmd(doc,"HX,NoSuchX,3");
        if (e) {
          Free(e->tag);
          Free(e);
        }
        DocDel(doc);break;
      case 30: MenuNewSub(cc,Fs);break;
      case 31: ExePutS2("switch(1){case 1...NoSuchX:break;}");break;
    }
  } catch {
    Fs->catch_except=TRUE;
    caught=TRUE;
  }
  if (m<=6 || m==12 || m==13 || m==30) token=TK_IDENT;
  if (m==7 || m==8 || m==9 || m==11) token=')';
  if (m==10) token=',';
  okay=caught==(m<=20 || 24<=m<=26 || m>=30) &&
       Fs->except_ch=='Compiler' && cc->token==token &&
       cc->error_cnt==2*(m<14 || m==30) && ExpressionCallers(m);
  Free(code);
  CmpCtrlDel(cc);
  return okay;
}

U0 ExpressionCallersProbe()
{
  Bool old=Silent(TRUE);
  I64 i,bits=0;
  for (i=0;i<32;i++)
    if (ExpressionSite(i)) Bts(&bits,i);
  Silent(old);
  "Expression callers %X DONE\n",bits;
}
ExpressionCallersProbe;
