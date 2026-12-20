// Document positions in Terry A. Davis's Compiler/Lex.HC and LexLib.HC.
U0 LexTailProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CLexFile *file=cc->lex_include_stk;
  CDoc *doc=DocNew;
  CDocEntry *text,*tail;
  I64 bits=0;
  U8 *pos;

  DocPrint(doc,"AB$$AN,\"tail\"$$");
  DocRecalc(doc);
  text=doc->head.next;
  tail=doc->head.last;
  Free(file->full_name);
  LexAttachDoc(cc,file,doc);
  if (text!=tail && LexGetChar(cc)=='A' && file->cur_entry==text)
    bits|=1;
  LexPush(cc);
  pos=cc->cur_buf_ptr;
  if (LexGetChar(cc)=='B' && !LexGetChar(cc) && file->cur_entry==tail)
    bits|=2;
  if (file->buf_ptr==pos && cc->cur_buf_ptr==pos+1)
    bits|=4;
  LexPush(cc);
  if (cc->lex_prs_stk->buf_ptr==pos+1 && !LexGetChar(cc) &&
      cc->cur_buf_ptr==pos+1 && file->cur_entry==tail)
    bits|=8;
  LexPopRestore(cc);
  if (cc->cur_buf_ptr==pos+1 && !LexGetChar(cc))
    bits|=16;
  LexPopRestore(cc);
  if (file->cur_entry==text && cc->cur_buf_ptr==pos && LexGetChar(cc)=='B')
    bits|=32;
  cc->flags|=CCF_IN_QUOTES;
  if (LexGetChar(cc)=='$$' && cc->dollar_cnt==2 && file->cur_entry==tail &&
      file->buf_ptr==cc->dollar_buf && cc->cur_buf_ptr==cc->dollar_buf+1)
    bits|=64;
  CmpCtrlDel(cc);
  "Lex tail %X DONE\n",bits;
}

LexTailProbe;
