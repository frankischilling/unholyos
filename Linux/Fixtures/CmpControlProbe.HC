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

I64 CmpControlStmtAPI()
{
  I64 type,sequence=0,checks=0;
  U8 *code;
  CCmpCtrl *cc=CmpCtrlNew("40+2;44-2;",CCF_DONT_FREE_BUF);
  Lex(cc);
  code=LexStmt2Bin(cc,&type);
  if (code && code!=INVALID_PTR) {
    if (type==RT_I64 && cc->token==TK_I64 && cc->cur_i64==44 && Call(code)==42)
      checks|=2048;
    Free(code);
  }
  code=LexStmt2Bin(cc,&type,0);
  if (code && code!=INVALID_PTR) {
    if (type==RT_I64 && cc->token==';' && Call(code)==42)
      checks|=4096;
    Free(code);
  }
  if (LexStmt2Bin(cc,&type)==INVALID_PTR && type==RT_I64 && cc->token==TK_EOF)
    checks|=8192;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("NOP NOP;37;",CCF_DONT_FREE_BUF);
  Lex(cc);
  if (LexStmt2Bin(cc,&type,CMPF_ONE_ASM_INS)==INVALID_PTR &&
      type==RT_I64 && cc->token==';')
    checks|=16384;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("42",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  try {
    code=LexStmt2Bin(cc,&type);
    if (code && code!=INVALID_PTR)
      Free(code);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt)
      checks|=32768;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew(MStrPrint(",*%d(I64 *)=19,,*%d(I64 *)+=23,*%d(I64 *),;",
        &sequence,&sequence,&sequence));
  Lex(cc);
  code=LexStmt2Bin(cc,&type);
  if (code && code!=INVALID_PTR) {
    if (type==RT_I64 && cc->token==TK_EOF && Call(code)==42 &&
        sequence==42)
      checks|=65536;
    Free(code);
  }
  CmpCtrlDel(cc);
  return checks;
}

I64 CmpControlCommaLocal()
{
  I64 i,j,sum=0;
  ,sum=1,,sum+=2,;
  for (,i=0,,j=4,;i<3;,i++,,j--)
    ,sum+=i,,sum+=j,;
  return sum;
}

I64 CmpControlForStep()
{
  I64 i,sum=0;
  for (i=0;i<4;{i++;if (i&1) sum+=i;},sum+=10)
    sum=sum*2+1;
  for (i=0;i<3;if (++i&1) sum+=i;else sum+=4;)
    sum+=10;
  for (i=0;i<2;{sum+=100;i++;})
    break;
  for (i=0;i<1;goto done)
    sum++;
  return -1;
done:
  return sum;
}

Bool CmpControlBlockResult(U8 *source,I64 expected_type,I64 expected_bits,
      I64 expected_token,Bool has_code=TRUE)
{
  CCmpCtrl *cc=CmpCtrlNew(source,CCF_DONT_FREE_BUF);
  I64 type,bits=0;
  U8 *code;
  Bool okay;
  Lex(cc);
  code=LexStmt2Bin(cc,&type);
  if (code && code!=INVALID_PTR) {
    bits=Call(code);
    Free(code);
    okay=has_code;
  } else
    okay=!has_code && code==INVALID_PTR;
  okay=okay && type==expected_type && bits==expected_bits &&
        cc->token==expected_token;
  CmpCtrlDel(cc);
  return okay;
}

U0 CmpControlProbe()
{
  I64 checks=0,result;
  CCmpCtrl *cc=CmpCtrlNew("40+2;",CCF_DONT_FREE_BUF);
  CLexFile *file=cc->lex_include_stk;

  if (sizeof(CCmpCtrl)==472 && offset(CCmpCtrl.error_cnt)==344 &&
      offset(CCmpCtrl.warning_cnt)==352 && offset(CCmpCtrl.pmt_line)==464)
    checks|=1;
  if (MSize(cc)==472 && MSize2(cc)==472+sizeof(CMemUsed) && MSize(file)==80)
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
  checks|=CmpControlLexAPI|CmpControlHashAPI|CmpControlStmtAPI;
  if (CmpControlCommaLocal==15)
    checks|=131072;
  if (CmpControlForStep==218)
    checks|=262144;
  if (CmpControlBlockResult("{};",RT_I64,0,';',FALSE) &&
      CmpControlBlockResult("{40+2;};",RT_I64,42,';') &&
      CmpControlBlockResult("{2.0+0.5;};",RT_F64,0x4004000000000000,';') &&
      CmpControlBlockResult("{1;},2.5;",RT_F64,0x4004000000000000,TK_EOF))
    checks|=524288;
  "Compiler control %X DONE\n",checks;
}
CmpControlProbe;
