I64 CmpControlLexAPI()
{
  I64 checks=0;
  U8 *src="4829 trailing text\r\n6541 second line\n",*text;
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF,"LexerDiag.HC");
  Bool raw=Raw(OFF);
  Fs->put_doc=doc;
  Lex(cc);
  LexPutToken(cc);
  LexPutLine(cc,src+5);
  LexSkipEol(cc);
  if (LexGetChar(cc)=='\n' && Lex(cc)==TK_I64 && cc->cur_i64==6541)
    checks|=256;
  LexPutPos(cc);
  LexWarn(cc,"Lexer API literal %% at ");
  LexWarn(cc);
  Fs->put_doc=saved;
  Raw(raw);
  text=DocSave(doc);
  if (StrMatch("INT:12DD",text) && StrMatch("trailing text",text) &&
      StrMatch("INT:198D",text) && StrMatch("second line",text) &&
      StrMatch("LexerDiag.HC,2",text) && StrMatch("Lexer API literal % at ",text) &&
      cc->warning_cnt==2 && !cc->error_cnt)
    checks|=512;
  Free(text);
  CmpCtrlDel(cc);
  DocDel(doc);
  return checks;
}

I64 CmpControlHashAPI()
{
  I64 size,checks=0;
  CHashTable *table=HashTableNew(1);
  CHashGeneric *entry=CAlloc(sizeof(CHashGeneric));
  entry->type=HTT_WORD;
  entry->str=StrNew("CmpControlTracked");
  HashAdd(entry,table);
  size=MSize2(entry)+MSize2(entry->str);
  if (HashEntrySize2(entry(CHashSrcSym *))==size &&
      HashTableSize2(table)==size+MSize2(table)+MSize2(table->body))
    checks=1024;
  HashTableDel(table);
  return checks;
}

U0 CmpControlProbe()
{
  I64 checks=0,result;
  CCmpCtrl *cc=CmpCtrlNew("40+2;",CCF_DONT_FREE_BUF);
  CLexFile *file=cc->lex_include_stk;

  if (sizeof(CCmpCtrl)==472 && offset(CCmpCtrl.error_cnt)==344 &&
      offset(CCmpCtrl.warning_cnt)==352 && offset(CCmpCtrl.pmt_line)==464)
    checks|=1;
  if (MSize(cc)==472 && MSize2(cc)==488 && MSize(file)==80)
    checks|=2;
  if (CmpCtrlSize(cc)==MSize2(cc)+MSize2(file)+MSize2(file->full_name))
    checks|=4;
  if (!cc->error_cnt && !cc->warning_cnt && !cc->pmt_line)
    checks|=8;
  CmpCtrlDel(cc);

  if (ExePutS("MSize(Fs->last_cc);")==472)
    checks|=16;

  cc=CmpCtrlNew("U0 CmpControlWarnProbe(){return 3;}",
        CCF_DONT_FREE_BUF|CCF_JUST_LOAD);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  result=ExeCmdLine(cc);
  if (result && !cc->error_cnt && cc->warning_cnt==1)
    checks|=32;
  QueRem(cc);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("CmpControlMissingSymbol;",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  try {
    Lex(cc);
    ExeCmdLine(cc);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt && !cc->warning_cnt)
      checks|=64;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("#exe {throw('CProbe');}\n0;",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  try
    Lex(cc);
  catch {
    if (Fs->except_ch=='CProbe')
      checks|=128;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  checks|=CmpControlLexAPI|CmpControlHashAPI;
  "Compiler control %X DONE\n",checks;
}
CmpControlProbe;
