U0 DocRecalcEntriesProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*wrap,*tail;
  I64 checks=0;

  entry=DocPrint(doc,"$$WW,1$$$$RM,7$$$$TX+H,\"abc def ghi\"$$");
  doc->cur_entry=entry;
  doc->cur_col=0;
  DocRecalc(doc);
  wrap=entry->next;
  tail=wrap->next;
  if (entry->type_u8==DOCT_TEXT && !StrCmp(entry->tag,"abc def ") &&
      wrap->type_u8==DOCT_SOFT_NEW_LINE && wrap->de_flags&DOCEF_HOLD &&
      tail->type_u8==DOCT_TEXT &&
      !StrCmp(tail->tag,"ghi") && tail->y==entry->y+1 &&
      tail->de_flags&DOCEF_HOLD)
    checks|=1;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$CB,\"Check\"$$");
  if (entry && entry->type_u8==DOCT_CHECK_BOX) {
    entry->tag[0]='{';
    entry->tag[2]='}';
    entry->de_flags|=DOCEF_CHECKED_COLLAPSED;
    DocRecalc(doc);
    if (!MemCmp(entry->tag,"[X]",3))
      checks|=2;
  }
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$TX,\"scroll\",SCX=6$$tail");
  if (entry && entry->de_flags&DOCEF_SCROLLING_X) {
    tail=entry->next;
    DocRecalc(doc);
    if (tail!=doc && tail->x==6 && entry->max_col==6)
      checks|=4;
    *entry->tag=0;
    DocRecalc(doc);
    if (tail!=doc && tail->x==0 && entry->max_col==6)
      checks|=8;
  }
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$FG,1$$tint");
  entry->attr=0xA3;
  DocRecalc(doc);
  if (entry->next->type.u8[1]==(doc->settings_head.cur_text_attr&0xF0|0xA3))
    checks|=16;
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"abc");
  doc->x=3;
  doc->y=0;
  DocRecalc(doc,RECALCt_FIND_CURSOR);
  if (doc->cur_entry==doc && !doc->cur_col && !doc->best_d)
    checks|=32;
  DocDel(doc);
  "Doc recalc entries %X DONE\n",checks;
}
DocRecalcEntriesProbe;
