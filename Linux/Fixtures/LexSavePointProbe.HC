Bool LexLimitProbe(U8 *src,I64 expected_token,I64 expected_value=0)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF,"LexLimitProbe.HC");
  Bool okay=FALSE,old_silent=Silent(TRUE);
  QueIns(cc,Fs->last_cc);
  try {
    if (Lex(cc)==expected_token && !cc->error_cnt) {
      if (expected_token==TK_IDENT)
        okay=cc->cur_str_len==STR_LEN && cc->cur_str[STR_LEN-1]==0;
      else if (expected_token==TK_CHAR_CONST)
        okay=cc->cur_i64==expected_value;
    }
  } catch {
    okay=!expected_token && Fs->except_ch=='Compiler' && cc->error_cnt==1;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  Silent(old_silent);
  return okay;
}

U0 LexSavePointProbe()
{
  CCmpCtrl *cc;
  CLexFile *file,*outer,*inner,*parent;
  U8 *next,*child_src="Child+23;",ident[STR_LEN+1];
  I64 checks=0,before;

  cc=CmpCtrlNew("Alpha+17;\nBeta",CCF_DONT_FREE_BUF);
  file=cc->lex_include_stk;
  if (Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"Alpha"))
    checks|=1;
  LexPush(cc);
  outer=cc->lex_prs_stk;
  if (outer && !outer->next && outer->buf_ptr==cc->cur_buf_ptr &&
      outer->line_num==1 && outer->last_U16=='+')
    checks|=2;
  if (Lex(cc)=='+' && Lex(cc)==TK_I64 && cc->cur_i64==17)
    checks|=4;
  LexPush(cc);
  inner=cc->lex_prs_stk;
  if (inner && inner!=outer && inner->next==outer && inner->last_U16==';')
    checks|=8;
  if (Lex(cc)==';' && Lex(cc)==TK_IDENT && file->line_num==2)
    checks|=16;
  next=cc->cur_buf_ptr;
  LexPopNoRestore(cc);
  if (cc->lex_prs_stk==outer && cc->cur_buf_ptr==next && file->line_num==2)
    checks|=32;
  cc->flags|=CCF_KEEP_NEW_LINES;
  LexPopRestore(cc);
  if (!cc->lex_prs_stk && cc->lex_include_stk==file && !file->next &&
      cc->token==TK_IDENT && !StrCmp(cc->cur_str,"Beta") &&
      file->line_num==1 && cc->last_U16=='+' &&
      cc->flags&CCF_KEEP_NEW_LINES)
    checks|=64;
  if (Lex(cc)=='+' && Lex(cc)==TK_I64 && cc->cur_i64==17 &&
      Lex(cc)==';' && Lex(cc)=='\n' && Lex(cc)==TK_IDENT &&
      !StrCmp(cc->cur_str,"Beta") && file->line_num==2)
    checks|=128;
  CmpCtrlDel(cc);

  before=Fs->data_heap->used_u8s;
  cc=CmpCtrlNew("xyz",CCF_DONT_FREE_BUF);
  LexPush(cc);
  if (LexGetChar(cc)=='x') {
    cc->last_U16='z';
    cc->flags|=CCF_USE_LAST_U16;
    LexPopRestore(cc);
    if (!cc->last_U16 && !(cc->flags&CCF_USE_LAST_U16) &&
        LexGetChar(cc)=='x')
      checks|=256;
  } else
    LexPopNoRestore(cc);
  cc->last_U16=0;
  cc->flags|=CCF_USE_LAST_U16;
  LexPush(cc);
  if (!(cc->flags&CCF_USE_LAST_U16) && !cc->lex_prs_stk->last_U16 &&
      LexGetChar(cc)=='y')
    checks|=512;
  LexPush(cc);
  CmpCtrlDel(cc);
  if (Fs->data_heap->used_u8s==before)
    checks|=1024;

  if (FileWrite("B:/SavePointChild.HC",child_src,StrLen(child_src))) {
    cc=CmpCtrlNew("#include \"B:/SavePointChild.HC\"\nParent",
          CCF_DONT_FREE_BUF);
    parent=cc->lex_include_stk;
    if (Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"Child")) {
      file=cc->lex_include_stk;
      LexPush(cc);
      if (Lex(cc)=='+' && Lex(cc)==TK_I64 && cc->cur_i64==23) {
        LexPopRestore(cc);
        if (cc->lex_include_stk==file && file->next==parent &&
            Lex(cc)=='+' && Lex(cc)==TK_I64 && cc->cur_i64==23 &&
            Lex(cc)==';' && Lex(cc)==TK_IDENT &&
            !StrCmp(cc->cur_str,"Parent") && cc->lex_include_stk==parent)
          checks|=2048;
      } else
        LexPopNoRestore(cc);
    }
    CmpCtrlDel(cc);
    Del("B:/SavePointChild.HC");
  }

  MemSet(ident,'a',STR_LEN);
  ident[STR_LEN]=0;
  if (LexLimitProbe(ident,0)) checks|=4096;
  ident[STR_LEN-1]=0;
  if (LexLimitProbe(ident,TK_IDENT)) checks|=8192;
  if (LexLimitProbe("'ABCDEFGHI'",0)) checks|=16384;
  if (LexLimitProbe("'ABCDEFGH'",TK_CHAR_CONST,'ABCDEFGH')) checks|=32768;

  "Lex save points %X DONE\n",checks;
}

LexSavePointProbe;
