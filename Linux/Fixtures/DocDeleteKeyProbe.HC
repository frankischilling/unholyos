CDoc *DeleteTestDoc()
{
  CDoc *doc=DocNew;
  doc->flags=(doc->flags|DOCF_NO_CURSOR)&~DOCF_ALLOW_UNDO;
  return doc;
}

CDocEntry *DeleteTestData(CDoc *doc,U8 *tag,I64 *value,Bool term)
{
  CDocEntry *entry=CAlloc(sizeof(CDocEntry)),*next=doc->head.next;
  entry->type=DOCT_DATA;
  entry->de_flags=DOCEF_TAG|DOCEF_AUX_STR|DOCEF_DEREF_DATA;
  if (term)
    entry->de_flags|=DOCEF_UPDATE_DATA|DOCEF_HAS_TERMINATOR;
  entry->tag=StrNew(tag);
  entry->aux_str=StrNew("%d");
  entry->raw_type=RT_I64;
  entry->data=value;
  entry->len=8;
  entry->max_col=StrLen(tag);
  entry->last=doc;
  entry->next=next;
  next->last=entry;
  doc->head.next=entry;
  return entry;
}

U0 DocDeleteKeyProbe()
{
  CDoc *doc=DeleteTestDoc();
  CDocEntry *entry,*left,*next;
  I64 bits=0,value=123;

  DocPrint(doc,"$$TX+CX,\"word\"$$");
  entry=doc->head.next;
  entry->max_col=4;
  doc->cur_entry=entry;
  doc->cur_col=1;
  DocPutKey(doc,0,SC_DELETE);
  if (doc->head.next==entry && doc->cur_entry==entry &&
      doc->cur_col==1 && !StrCmp(entry->tag,"wrd"))
    bits|=1;
  DocDel(doc);

  doc=DeleteTestDoc;
  DocPrint(doc,"abc$$ID,2$$xyz");
  left=doc->head.next;
  entry=left->next;
  next=entry->next;
  left->max_col=3;
  doc->cur_entry=next;
  doc->cur_col=next->min_col;
  DocPutKey(doc,CH_BACKSPACE,SC_BACKSPACE);
  if (left->next==next && !StrCmp(left->tag,"abc") &&
      doc->cur_entry==next && doc->cur_col==next->min_col)
    bits|=2;
  DocDel(doc);

  doc=DeleteTestDoc;
  DocPrint(doc,"left\nright\nhard\nlast");
  left=doc->head.next;
  left->max_col=4;
  entry=left->next;
  entry->type_u8=DOCT_SOFT_NEW_LINE;
  next=entry->next;
  next->next->next->next->type_u8=DOCT_SOFT_NEW_LINE;
  doc->cur_entry=next;
  doc->cur_col=next->min_col;
  DocPutKey(doc,CH_BACKSPACE,SC_BACKSPACE);
  if (left->next==next && doc->cur_entry==next &&
      !StrCmp(left->tag,"lef") && next->next->type_u8==DOCT_NEW_LINE &&
      next->next->next->next->type_u8==DOCT_SOFT_NEW_LINE)
    bits|=4;
  DocDel(doc);

  doc=DeleteTestDoc;
  DocPrint(doc,"$$ID,2$$text");
  entry=doc->head.next;
  next=entry->next;
  entry->de_flags|=DOCEF_FILTER_SKIP;
  doc->cur_entry=entry;
  doc->cur_col=entry->min_col;
  DocPutKey(doc,0,SC_DELETE);
  if (doc->head.next==entry && entry->next==next &&
      doc->cur_entry==next && doc->cur_col==next->min_col)
    bits|=8;
  DocDel(doc);

  doc=DeleteTestDoc;
  DocPrint(doc,"k\n");
  entry=doc->head.next;
  next=entry->next;
  entry->max_col=1;
  doc->cur_entry=entry;
  doc->cur_col=0;
  DocPutKey(doc,0,SC_DELETE);
  if (doc->head.next==entry && !*entry->tag &&
      doc->cur_entry==next && doc->cur_col==next->min_col)
    bits|=16;
  DocDel(doc);

  doc=DeleteTestDoc;
  doc->flags|=DOCF_FORM;
  DocPrint(doc,"tail");
  entry=DeleteTestData(doc,"123_",&value,TRUE);
  doc->cur_entry=entry;
  doc->cur_col=1;
  DocPutKey(doc,0,SC_DELETE);
  if (doc->head.next==entry && doc->cur_entry==entry && doc->cur_col==1 &&
      !StrCmp(entry->tag,"13_") && value==123)
    bits|=32;
  if (doc->head.next==entry) {
    entry->max_col=3;
    doc->cur_col=2;
    DocPutKey(doc,0,SC_DELETE);
    if (doc->head.next==entry && doc->cur_entry==entry && doc->cur_col==2 &&
        !StrCmp(entry->tag,"13_"))
      bits|=64;
  }
  DocDel(doc);

  doc=DeleteTestDoc;
  DocPrint(doc,"tail");
  entry=DeleteTestData(doc,"123",&value,FALSE);
  doc->cur_entry=entry;
  doc->cur_col=2;
  DocPutKey(doc,CH_BACKSPACE,SC_BACKSPACE);
  if (doc->head.next==entry && doc->cur_entry==entry && doc->cur_col==1 &&
      !StrCmp(entry->tag,"13"))
    bits|=128;
  DocDel(doc);

  doc=DeleteTestDoc;
  DocPrint(doc,"xy");
  entry=doc->head.next;
  entry->max_col=2;
  doc->cur_entry=entry;
  doc->cur_col=1;
  DocPutKey(doc,0,SC_DELETE|SCF_KEY_DESC);
  if (!StrCmp(entry->tag,"xy") && doc->cur_entry==entry &&
      doc->cur_col==1 && !StrCmp(keydev.desc,"Char  /Delete"))
    bits|=256;
  DocPutKey(doc,0,SC_DELETE|SCF_KEY_UP);
  if (doc->head.next==entry && !StrCmp(entry->tag,"x") && doc->cur_entry==doc)
    bits|=512;
  DocDel(doc);
  "Delete Keys %X DONE\n",bits;
}
DocDeleteKeyProbe;
