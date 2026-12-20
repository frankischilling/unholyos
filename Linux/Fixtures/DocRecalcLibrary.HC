// Cursor and deletion rules in Terry A. Davis's Adam/DolDoc/DocRecalcLib.HC.
U0 RecalcLibrary()
{
  CDoc *doc=DocNew;
  CDocEntry *hold,*skip,*cut,*tail;
  I64 bits=0;

  doc->x=4;
  doc->y=-3;
  if (DocCharDist(doc,1,1)==1600 && !DocCharDist(doc,4,-3)) bits|=1;
  doc->x=doc->y=0;
  if (DocCharDist(doc,0x10000000,0x10000000)==I64_MIN &&
      DocCharDist(doc,0x100000000,1)==64) bits|=2;

  hold=DocEntryNewBase(doc,DOCT_NEW_LINE,DOCEF_HOLD);
  skip=DocEntryNewBase(doc,DOCT_NEW_LINE,DOCEF_FILTER_SKIP);
  cut=DocEntryNewBase(doc,DOCT_NEW_LINE);
  tail=DocEntryNewBase(doc,DOCT_NEW_LINE);
  DocInsEntry(doc,hold);
  DocInsEntry(doc,skip);
  DocInsEntry(doc,cut);
  DocInsEntry(doc,tail);
  doc->cur_entry=cut;
  tail->min_col=7;
  DocDelToNum(doc,I64_MIN);
  DocDelToNum(doc,2);
  if (doc->head.next==hold && hold->next==skip && skip->next==cut &&
      cut->next==tail && doc->cur_entry==cut) bits|=4;
  DocDelToNum(doc,3);
  if (skip->next==tail && tail->last==skip && doc->cur_entry==tail &&
      doc->cur_col==7) bits|=8;
  DocDelToEntry(doc,skip,FALSE);
  if (doc->head.next==hold && hold->next==skip && skip->next==tail) bits|=16;
  doc->cur_entry=hold;
  DocDelToEntry(doc,skip,TRUE);
  if (doc->head.next==tail && tail->last==doc && doc->cur_entry==tail &&
      doc->cur_col==7) bits|=32;
  DocDelToEntry(doc,tail,FALSE);
  if (doc->head.next==doc && doc->head.last==doc && doc->cur_entry==doc)
    bits|=64;
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"line one\nline two");
  DocTop(doc);
  if (doc->cur_entry==doc->head.next && !doc->cur_col && !doc->top_line_num)
    bits|=128;
  DocBottom(doc);
  if (doc->cur_entry==doc && !doc->cur_col) bits|=256;
  doc->head.next->de_flags|=DOCEF_HOLD;
  DocClear(doc);
  if (doc->head.next!=doc && doc->head.next->de_flags&DOCEF_HOLD) bits|=512;
  DocClear(doc,TRUE);
  if (doc->head.next==doc && doc->cur_entry==doc) bits|=1024;
  DocDel(doc);
  "Recalc library %X DONE\n",bits;
}
RecalcLibrary;
