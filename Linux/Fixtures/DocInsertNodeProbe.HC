CDoc *InsertTestDoc(U8 *text)
{
  CDoc *doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"%s",text);
  return doc;
}

U0 DocInsertNodeProbe()
{
  CDoc *doc=InsertTestDoc("abcd");
  CDocEntry *entry=doc->cur_entry=doc->head.next,*nl,*inserted;
  I64 checks=0;
  doc->cur_col=2;
  entry->max_col=4;
  DocPutKey(doc,'X',0);
  if (entry->next==doc && !StrCmp(entry->tag,"abXcd") &&
      entry->max_col==5 && doc->cur_entry==entry && doc->cur_col==3)
    checks|=1;
  DocDel(doc);

  doc=InsertTestDoc("abcd");
  entry=doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  entry->max_col=4;
  doc->flags|=DOCF_OVERSTRIKE;
  DocPutKey(doc,'X',0);
  if (entry->next==doc && !StrCmp(entry->tag,"abXd") &&
      entry->max_col==4 && doc->cur_entry==entry && doc->cur_col==3)
    checks|=2;
  DocDel(doc);

  doc=InsertTestDoc("abc\nend");
  nl=doc->cur_entry=doc->head.next->next;
  nl->x=11;
  nl->y=4;
  nl->page_line_num=5;
  doc->cur_col=0;
  DocPutKey(doc,'X',0);
  inserted=nl->last;
  if (inserted->type_u8==DOCT_TEXT && !StrCmp(inserted->tag,"X") &&
      inserted->x==12 && inserted->y==4 && inserted->page_line_num==5 &&
      doc->cur_entry==nl && !doc->cur_col)
    checks|=4;
  DocDel(doc);

  "Typed Entries %X DONE\n",checks;
}
DocInsertNodeProbe;
