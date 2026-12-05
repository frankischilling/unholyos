CDoc *CursorTestDoc(U8 *text)
{
  CDoc *doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"%s",text);
  return doc;
}

Bool CursorTestSplit(CDoc *doc,U8 *first,U8 *second,U8 *third)
{
  CDocEntry *a=doc->head.next,*b=a->next,*c=b->next;
  return a!=doc && b!=doc && c!=doc && c->next==doc &&
         !StrCmp(a->tag,first) && !StrCmp(b->tag,second) &&
         !StrCmp(c->tag,third);
}

U0 DocCursorNodeProbe()
{
  CDoc *doc=CursorTestDoc("abcd");
  CDocEntry *a,*b,*c,*soft,*indent;
  I64 checks=0,sel=1<<DOCEt_SEL;

  a=doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  a->max_col=4;
  EdCursorLeft(doc);
  if (CursorTestSplit(doc,"a","b","cd") &&
      doc->cur_entry==a->next && !doc->cur_col)
    checks|=1;
  DocDel(doc);

  doc=CursorTestDoc("abcd");
  a=doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  a->max_col=4;
  EdCursorRight(doc);
  if (CursorTestSplit(doc,"ab","c","d") &&
      doc->cur_entry==doc->head.last && !doc->cur_col)
    checks|=2;
  DocDel(doc);

  doc=CursorTestDoc("abcd");
  a=doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  a->max_col=4;
  DocPutKey(doc,0,SC_CURSOR_LEFT|SCF_SHIFT);
  if (CursorTestSplit(doc,"a","b","cd")) {
    b=a->next;
    c=b->next;
    if (!(a->type&sel) && b->type&sel && !(c->type&sel) &&
        doc->cur_entry==b && !doc->cur_col)
      checks|=4;
  }
  DocDel(doc);

  doc=CursorTestDoc("abcd");
  a=doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  a->max_col=4;
  a->type|=sel;
  DocPutKey(doc,0,SC_CURSOR_RIGHT);
  if (CursorTestSplit(doc,"ab","c","d")) {
    b=a->next;
    c=b->next;
    if (a->type&sel && !(b->type&sel) && c->type&sel &&
        doc->cur_entry==c && !doc->cur_col)
      checks|=8;
  }
  DocDel(doc);

  doc=CursorTestDoc("a\nb");
  a=doc->cur_entry=doc->head.next;
  a->max_col=1;
  soft=a->next;
  soft->type_u8=DOCT_SOFT_NEW_LINE;
  soft->max_col=0;
  b=soft->next;
  doc->cur_col=0;
  DocPutKey(doc,0,SC_CURSOR_RIGHT);
  if (doc->cur_entry==soft && !doc->cur_col) {
    DocPutKey(doc,0,SC_CURSOR_RIGHT);
    if (doc->cur_entry==b && doc->cur_col==b->min_col)
      checks|=16;
  }
  DocDel(doc);

  doc=CursorTestDoc("a\n$$ID,2$$b");
  a=doc->head.next;
  a->max_col=1;
  soft=a->next;
  soft->type_u8=DOCT_SOFT_NEW_LINE;
  indent=soft->next;
  b=indent->next;
  doc->cur_entry=b;
  doc->cur_col=b->min_col;
  DocPutKey(doc,0,SC_CURSOR_LEFT|SCF_SHIFT);
  if (doc->cur_entry==a && !doc->cur_col && a->type&sel &&
      soft->type&sel && indent->type&sel && !(b->type&sel))
    checks|=32;
  DocDel(doc);

  doc=CursorTestDoc("ab$$FG,4$$cd\nend");
  a=doc->cur_entry=doc->head.next;
  b=a->next;
  c=b->next;
  a->y=b->y=c->y=1;
  a->max_col=c->max_col=2;
  c->next->y=2;
  doc->cur_col=1;
  DocPutKey(doc,0,SC_CURSOR_RIGHT|SCF_CTRL);
  if (doc->cur_entry==c && doc->cur_col==1) {
    DocPutKey(doc,0,SC_CURSOR_LEFT|SCF_CTRL);
    if (doc->cur_entry==a && !doc->cur_col && a->next==b && b->next==c)
      checks|=64;
  }
  DocDel(doc);

  "Cursor Nodes %X DONE\n",checks;
}
DocCursorNodeProbe;
