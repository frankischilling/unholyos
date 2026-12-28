// Walk the live parser and relocation frames from Terry A. Davis's
// Compiler/Asm.HC, AsmResolve.HC and CMain.HC.
I64 af_bits;

U0 AfPath(U8 *path,I64 mode)
{
  *path=0;
  if (1<=mode<=5 || 10<=mode<=14 || 19<=mode<=22 || 26<=mode<=29)
    StrCpy(path,"ExeCmdLine PrsStreamBlk Lex ");
  if (mode==29) {
    CatPrint(path,"CmpJoin CmpBuf Cmp");
    return;
  }
  if (mode==22)
    CatPrint(path,"PrsUnaryTerm ");
  if (mode==5 || 21<=mode<=22)
    CatPrint(path,"PrsExpression2 PrsExpression LexExpression2Bin IsLexExpression2Bin ");
  switch (mode) {
    case 5: case 8: case 23: CatPrint(path,"PrsAsmImm PrsAsmArg "); break;
    case 7: case 9: case 21: case 22: CatPrint(path,"AsmLexExpression "); break;
    case 14: CatPrint(path,"PrsAsmArg "); break;
    case 15: case 17: case 25: CatPrint(path,"AsmResolve AOTLocalsResolve "); break;
    case 16: case 18: CatPrint(path,"AsmResolve AOTGlblsResolve "); break;
    case 19: case 20: CatPrint(path,"PrsBinFile "); break;
  }
  if (mode==2 || mode==4 || mode==6 || mode==9 || mode==11 || mode==13 ||
      mode==24 || 26<=mode<=28)
    CatPrint(path,"PrsAsmDefine ");
  if (mode!=16 && mode!=18)
    CatPrint(path,"PrsAsmBlk PrsStmt ");
  if (mode==11)
    CatPrint(path,"LexStmt2Bin ");
  if (mode!=10 && mode!=12)
    CatPrint(path,"CmpJoin PrsStmt ");
  if (mode==4 || mode==5 || mode==11 || mode==23 || mode==24)
    CatPrint(path,"PrsStmt PrsFun PrsGlblVarLst PrsStmt ");
  if (10<=mode<=12)
    CatPrint(path,"LexStmt2Bin CmpJoin CmpBuf Cmp");
  else
    CatPrint(path,"LexStmt2Bin ExeCmdLine ExePutS");
}

Bool AfSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

I64 AfTrail(I64 mode)
{
  I64 i,*bp=GetRBP,width=1,single=0;
  U8 path[384],name[32],*pc[26],*code;
  CCmpCtrl *cc;
  CAsmUnresolvedRef *ref;
  for (i=0;i<26;i++) pc[i]=Caller(i);
  if (!AfSite(pc[0],"AfTrail") || bp[1]!=pc[1]) return 4;
  AfPath(path,mode);
  if (26<=mode<=28) width=1<<(mode-25);
  if (mode==24) width=4;
  if (mode==23 || mode==24) single=CMPF_ONE_ASM_INS;
  for (i=2;*path;i++) {
    StrFirstRem(path," ",name);
    bp=*bp;
    if (i>=25 || !ChkPtr(bp) || bp[1]!=pc[i] || !AfSite(pc[i],name)) return 4;
    if (i==2) {
      code=bp[2];
      if (!code || pc[1]<code || pc[1]-code>128) return 4;
    } else {
      if (i==3) {
        cc=bp[2];
        if (!ChkPtr(cc)) return 4;
      }
      if (AfSite(pc[i-1],"CmpBuf")) {
        if (!StrMatch("AfCase.PRJ",bp[2]) || !bp[4] || !bp[5]) return 4;
      } else if (bp[2]!=cc)
        return 4;
      if (AfSite(pc[i-1],"PrsAsmDefine") && bp[3]!=width) return 4;
      if (AfSite(pc[i-1],"PrsAsmBlk") && bp[3]!=single) return 4;
      if (AfSite(pc[i-1],"PrsAsmImm") && bp[3]!=&cc->aotc->arg2) return 4;
      if (AfSite(pc[i-1],"PrsAsmArg") && (bp[3]!=&cc->aotc->arg2 || bp[4])) return 4;
      if (AfSite(pc[i-1],"AsmResolve")) {
        ref=bp[3];
        if (!ChkPtr(ref) || ref->machine_code!=code || bp[5]) return 4;
      }
      if (AfSite(pc[i-1],"AOTGlblsResolve") && bp[3]!=cc->aot) return 4;
      if (AfSite(pc[i-1],"CmpJoin")) {
        if (!StrCmp(name,"CmpBuf")) {
          if (mode==29) {
            if (bp[3]!=CMPF_LEX_FIRST) return 4;
          } else if (bp[3]!=(CMPF_LEX_FIRST|CMPF_PRS_SEMICOLON)) return 4;
        } else if (single) {
          if (bp[3]!=(CMPF_ASM_BLK|single)) return 4;
        } else if (bp[3]!=(CMPF_ASM_BLK|CMPF_PRS_SEMICOLON)) return 4;
      }
    }
  }
  bp=*bp;
  if (!ChkPtr(bp) || bp[1]!=pc[i] || !AfSite(pc[i],"AfCheck")) return 4;
  try {
    throw('Asm',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && AfSite(Fs->except_callers[0],"AfTrail"))
      Bts(&af_bits,mode-1);
  }
  return 4;
}

U0 AfCheck()
{
  CCmpCtrl *outer=Fs->last_cc;
  U8 *src,*stk=GetRSP;
  af_bits=0;
  ExePutS("asm { DU8 #exe{AfTrail(1);}7, #exe{AfTrail(2);}8; MOV AL,#exe{AfTrail(3);}9 }");
  ExePutS("U0 AfTest() {asm { DU8 2 DUP(#exe{AfTrail(4);}7);MOV RAX,1+#exe{AfTrail(5);}2 }}");
  ExePutS("asm { DU8 AfTrail(6); ALIGN 8,AfTrail(7) MOV EAX,AfTrail(8) }");
  ExePutS("asm { DU8 2 DUP(AfTrail(9)); }");
  src="#exe{AfTrail(29);} asm { #exe{AfTrail(12);} NOP DU8 #exe{AfTrail(10);}4; }\n"
      "U0 AfAot(){asm { DU8 1,#exe{AfTrail(11);}4; }}";
  if (FileWrite("B:/AfCase.PRJ",src,StrLen(src))) {
    if (!Cmp("B:/AfCase.PRJ")) Bts(&af_bits,29);
    Del("B:/AfCase.PRJ");
    Del("B:/AfCase.BIN.Z");
  }
  ExePutS("asm { DU8 \"xx\" #exe {AfTrail(13);} \"yy\"; }");
  ExePutS("asm { MOV EAX,[RBX+#exe{AfTrail(14);}16] }");
  ExePutS("asm { DU64 AfTrail(15)+@@Late; @@Late: NOP }");
  ExePutS("asm { DU64 AfTrail(16)+AfGlobal; AfGlobal: NOP }");
  ExePutS("asm { MOV RAX,AfTrail(17)+@@Later @@Later: NOP }");
  ExePutS("asm { MOV RCX,AfTrail(18)+AfNext AfNext: NOP }");
  if (FileWrite("B:/AfCase.BIN","123",3)) {
    ExePutS("asm { BINFILE \"B:/AfCase.BIN\" #exe{AfTrail(19);}; #exe{AfTrail(20);} NOP }");
    Del("B:/AfCase.BIN");
  }
  ExePutS("asm { ALIGN 4,0+#exe{AfTrail(21);}8 }");
  ExePutS("asm { ALIGN 4,0#exe{AfTrail(22);} }");
  ExePutS("U0 AfSingle(){MOV EAX,AfTrail(23)}");
  ExePutS("U0 AfDouble(){NOP DU32 AfTrail(24);}");
  ExePutS("asm { JMP I32 AfTrail(25)+@@Late+500 @@Late: NOP }");
  ExePutS("asm { DU16 1,#exe{AfTrail(26);}2; DU32 3,#exe{AfTrail(27);}4; "
          "DU64 5,#exe{AfTrail(28);}6; }");
  if (stk==GetRSP && Fs->last_cc==outer)
    Bts(&af_bits,30);
}
AfCheck;
"Assembler frames %X DONE\n",af_bits;
