U0 DocUndoProbe()
{
  CDoc *doc=DocNew;
  U8 *line;
  I64 checks=0,col;

  doc->flags|=DOCF_ALLOW_UNDO|DOCF_NO_CURSOR;
  DocPrint(doc,"abcd");
  DocTop(doc);
  DocRecalc(doc);
  EdCursorRight(doc);
  doc->undo_head.time_stamp=-cnts.time_stamp_freq*16;
  DocPutKey(doc,'x',0x2D);
  if (doc->undo_cnt==1)
    checks|=1;

  doc->undo_head.last->time_stamp=-cnts.time_stamp_freq*16;
  DocPutKey(doc,'y',0x15);
  if (doc->undo_cnt==2)
    checks|=2;

  DocPutKey(doc,CH_BACKSPACE,SCF_ALT|0x0E);
  line=DocScanLine(doc,doc->head.next,&col);
  if (doc->undo_cnt==1 && !StrCmp(line,"axbcd") && col==2)
    checks|=4;
  Free(line);

  DocPutKey(doc,CH_BACKSPACE,SCF_ALT|0x0E);
  line=DocScanLine(doc,doc->head.next,&col);
  if (!doc->undo_cnt && !StrCmp(line,"abcd") && col==1)
    checks|=8;
  Free(line);

  if (doc->flags&DOCF_NO_CURSOR && doc->undo_head.next==&doc->undo_head &&
      doc->undo_head.last==&doc->undo_head)
    checks|=16;
  DocDel(doc);
  "Doc undo %X\n",checks;
}
DocUndoProbe;
