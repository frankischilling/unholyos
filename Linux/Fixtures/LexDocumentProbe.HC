// Empty and nested inputs from Terry A. Davis's Compiler/Lex.HC.
U0 LexDocumentProbe()
{
  I64 bits=0,bytes;
  CCmpCtrl *cc=CmpCtrlNew("A+B;",CCF_DONT_FREE_BUF);
  CLexFile *parent=cc->lex_include_stk,*file;
  CDoc *doc=DocNew("B:/EmptyInput.HC");
  U8 *buf;

  Lex(cc);
  LexAttachDoc(cc,,doc);
  file=cc->lex_include_stk;
  buf=file->buf;
  if (buf && !*buf && file->buf_ptr==buf && file->line_start==buf &&
      cc->cur_buf_ptr==buf && !file->flags && file->line_num==1)
    bits|=1;
  if (file->doc==doc && file->next==parent && !file->last_U16 &&
      parent->last_U16=='+' && !(cc->flags&CCF_USE_LAST_U16))
    bits|=2;
  if (LexGetChar(cc)=='+' && cc->lex_include_stk==parent &&
      LexGetChar(cc)=='B' && LexGetChar(cc)==';') bits|=4;
  CmpCtrlDel(cc);
  if (bits&1) {
    DocPrint(doc,"X;");
    DocRecalc(doc);
    cc=CmpCtrlNew(,CCF_DONT_FREE_BUF);
    file=cc->lex_include_stk;
    Free(file->full_name);
    LexAttachDoc(cc,file,doc);
    if (file->flags&LFSF_DOC && !file->buf && LexGetChar(cc)=='X')
      bits|=8;
    CmpCtrlDel(cc);
    DocDel(doc);
  }

  doc=DocNew("B:/NoTokens.HC");
  DocPrint(doc,"\n\n");
  DocRecalc(doc);
  cc=CmpCtrlNew;
  file=cc->lex_include_stk;
  Free(file->full_name);
  LexAttachDoc(cc,file,doc);
  buf=file->buf;
  if (buf && !file->flags && file->doc==doc && file->line_num==1 &&
      !LexGetChar(cc) && !LexGetChar(cc) && cc->cur_buf_ptr==buf) bits|=16;
  bytes=CmpCtrlSize(cc);
  cc->flags|=CCF_DONT_FREE_BUF;
  if (buf && bytes==CmpCtrlSize(cc)+MSize2(buf)) bits|=32;
  CmpCtrlDel(cc);
  Free(buf);
  DocDel(doc);

  cc=CmpCtrlNew("Q",CCF_DONT_FREE_BUF);
  LexAttachDoc(cc,,,"B:/MissingLexDocument.HC");
  file=cc->lex_include_stk;
  doc=NULL;
  if (!file->flags) doc=file->doc;
  if (doc && doc->flags&DOCF_DBL_DOLLARS && file->buf && !file->flags &&
      !StrCmp(file->full_name,doc->filename.name) && LexGetChar(cc)=='Q')
    bits|=64;
  CmpCtrlDel(cc);
  if (doc) DocDel(doc);
  "Lex document %X DONE\n",bits;
}

LexDocumentProbe;
