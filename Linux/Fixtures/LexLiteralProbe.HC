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

U0 LexLiteralExtStr()
{
  CCmpCtrl *cc;
  U8 *st,*first,*pos;
  I64 size;

  cc=CmpCtrlNew("Word \"tail\";",CCF_DONT_FREE_BUF);
  Lex(cc);
  first=cc->cur_str;
  pos=cc->cur_buf_ptr;
  st=LexExtStr(cc,&size);
  if (st==first && !StrCmp(st,"Word") && size==5 &&
      cc->token==TK_IDENT && cc->cur_buf_ptr==pos && !cc->cur_str &&
      Lex(cc)==TK_STR && !StrCmp(cc->cur_str,"tail"))
    lex_literal_checks|=128;
  Free(st);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("Word+42;",CCF_DONT_FREE_BUF);
  Lex(cc);
  pos=cc->cur_buf_ptr;
  st=LexExtStr(cc,&size,FALSE);
  if (st && !StrCmp(st,"Word") && size==5 &&
      cc->token==TK_IDENT && cc->cur_buf_ptr==pos && !cc->cur_str)
    lex_literal_checks|=256;
  Free(st);
  st=LexExtStr(cc,&size);
  if (!st && size==5 && cc->token==TK_IDENT && cc->cur_buf_ptr==pos &&
      Lex(cc)=='+')
    lex_literal_checks|=512;
  Free(st);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("\"a\\0b\" \"cd\";",CCF_DONT_FREE_BUF);
  Lex(cc);
  st=LexExtStr(cc,&size);
  if (st && size==6 && !MemCmp(st,"a\0bcd",6) && cc->token==';')
    lex_literal_checks|=1024;
  Free(st);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("\"a\"\\\n\"b\";",CCF_DONT_FREE_BUF);
  Lex(cc);
  st=LexExtStr(cc,&size,FALSE);
  if (st && size==3 && !StrCmp(st,"ab") && cc->token==TK_STR &&
      Lex(cc)==';')
    lex_literal_checks|=2048;
  Free(st);
  CmpCtrlDel(cc);
}

U0 LexLiteralAttachDoc()
{
  CCmpCtrl *cc;
  CLexFile *file;
  CDoc *doc;

  cc=CmpCtrlNew("Old+7;",CCF_DONT_FREE_BUF);
  Lex(cc);
  file=cc->lex_include_stk;
  doc=DocNew("B:/LexLiteralAttach.HC");
  DocPrint(doc,"NewName;");
  DocRecalc(doc);
  Free(file->full_name);
  LexAttachDoc(cc,file,doc);
  if (cc->flags&CCF_USE_LAST_U16 && cc->last_U16=='+' &&
      LexGetChar(cc)=='+' && Lex(cc)==TK_IDENT &&
      !StrCmp(cc->cur_str,"NewName") && Lex(cc)==';')
    lex_literal_checks|=4096;
  CmpCtrlDel(cc);
  DocDel(doc);

  cc=CmpCtrlNew("Head+9;",CCF_DONT_FREE_BUF);
  Lex(cc);
  file=cc->lex_include_stk;
  doc=DocNew("B:/LexLiteralNested.HC");
  DocPrint(doc,"Child;");
  DocRecalc(doc);
  LexAttachDoc(cc,,doc);
  if (cc->lex_include_stk->next==file && file->last_U16=='+' &&
      !(cc->flags&CCF_USE_LAST_U16) && Lex(cc)==TK_IDENT &&
      !StrCmp(cc->cur_str,"Child") && Lex(cc)==';' &&
      cc->lex_include_stk==file && Lex(cc)=='+' &&
      Lex(cc)==TK_I64 && cc->cur_i64==9)
    lex_literal_checks|=8192;
  CmpCtrlDel(cc);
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
  LexLiteralExtStr;
  LexLiteralAttachDoc;
  Silent(old_silent);
  "Lex literal %X DONE\n",lex_literal_checks;
}

LexLiteralProbe;
