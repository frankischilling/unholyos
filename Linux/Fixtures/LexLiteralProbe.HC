I64 lex_literal_checks=0;

U0 LexLiteralExpression(U8 *src,I64 expected,I64 bit,Bool str=FALSE)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  U8 *code=NULL,*result;
  I64 type;
  Bool old_silent=Silent(TRUE);
  QueIns(cc,Fs->last_cc);
  try {
    Lex(cc);
    code=LexExpression2Bin(cc,&type);
    if (code && cc->token==';' && type==RT_I64) {
      result=Call(code);
      if (str) {
        if (!StrCmp(result,expected)) lex_literal_checks|=bit;
      } else if (result(I64)==expected)
        lex_literal_checks|=bit;
    }
  } catch {
    Fs->catch_except=TRUE;
  }
  Free(code);
  QueRem(cc);
  CmpCtrlDel(cc);
  Silent(old_silent);
}

U0 LexLiteralProbe()
{
  Bool old_silent=Silent(TRUE);
  U8 *module="public I64i LexLiteralAOTDefault(U8 *s=(\"abc\"+1)){return *s;}\n"
      "public I64i LexLiteralAOTCheck(){return LexLiteralAOTDefault();}\n";
  CBlkDev *bd;
  LexLiteralExpression("\"hello\";","hello",1,TRUE);
  LexLiteralExpression("\"ab\" \"cd\"+1;","bcd",2,TRUE);
  LexLiteralExpression("StrLen(\"hello\");",5,4);
  LexLiteralExpression("StrCmp(\"abc\",\"abc\");",0,8);
  try {
    ExePutS2("I64 LexLiteralDefault(U8 *s=(\"abc\"+1)){return *s;}"
      "if (LexLiteralDefault()==98 && LexLiteralDefault(\"x\")==120)"
      "lex_literal_checks|=16;");
  } catch {
    Fs->catch_except=TRUE;
  }
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  try {
    if (FileWrite("B:/LexLiteralAOT.HC",module,StrLen(module)) &&
        !Cmp("B:/LexLiteralAOT.HC",,"B:/LexLiteralAOT.BIN.Z") &&
        Load("B:/LexLiteralAOT.BIN.Z",LDF_SILENT) &&
        CallExtStr("LexLiteralAOTCheck")==98)
      lex_literal_checks|=64;
  } catch {
    Fs->catch_except=TRUE;
  }
  try {
    ExePutS2("#if StrLen(\"abc\")==3\nlex_literal_checks|=32;\n#endif\n");
  } catch {
    Fs->catch_except=TRUE;
  }
  Silent(old_silent);
  "Lex literal %X DONE\n",lex_literal_checks;
}

LexLiteralProbe;
