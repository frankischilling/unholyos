CDoc *DataKeyDoc(U8 *text,I64 len)
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  doc->flags|=DOCF_NO_CURSOR;
  entry=DocPrint(doc,"%s","$$DA-TRM,A=\"Value:%5d\"$$");
  Free(entry->tag);
  entry->tag=CAlloc(16,doc->mem_task);
  StrCpy(entry->tag,text);
  entry->min_col=0;
  entry->max_col=StrLen(text);
  entry->len=len;
  doc->cur_entry=entry;
  doc->cur_col=2;
  return doc;
}

U0 DocDataKeyProbe()
{
  CDoc *doc=DataKeyDoc("1234",6);
  CDocEntry *entry=doc->cur_entry,*prefix;
  I64 checks=0;

  DocPutKey(doc,'X',0);
  if (!StrCmp(entry->tag,"12X34") && doc->cur_col==3 &&
      entry->max_col==5 && doc->cur_entry==entry)
    checks|=1;
  DocDel(doc);

  doc=DataKeyDoc("1234",4);
  entry=doc->cur_entry;
  doc->flags|=DOCF_OVERSTRIKE;
  DocPutKey(doc,'X',0);
  if (!StrCmp(entry->tag,"12X4") && doc->cur_col==3 &&
      entry->max_col==4 && doc->cur_entry==entry)
    checks|=2;
  DocDel(doc);

  doc=DataKeyDoc("12_",8);
  entry=doc->cur_entry;
  doc->flags|=DOCF_FORM|DOCF_OVERSTRIKE;
  entry->de_flags|=DOCEF_HAS_TERMINATOR;
  DocPutKey(doc,'X',0);
  if (!StrCmp(entry->tag,"12X_") && doc->cur_col==3 &&
      entry->max_col==3 && doc->cur_entry==entry)
    checks|=4;
  DocDel(doc);

  doc=DataKeyDoc("1234",4);
  entry=doc->cur_entry;
  entry->de_flags|=DOCEF_REMALLOC_DATA|DOCEF_DEREF_DATA;
  entry->data=StrNew("1234",doc->mem_task);
  DocPutKey(doc,'X',0);
  if (!StrCmp(entry->tag,"12X34") && doc->cur_col==3 &&
      entry->max_col==5 && entry->len>4 &&
      entry->len==MSize(entry->tag)-2 &&
      MSize(entry->data)>=entry->len+2)
    checks|=8;
  DocDel(doc);

  doc=DataKeyDoc("1234",4);
  entry=doc->cur_entry;
  doc->flags|=DOCF_FORM|DOCF_OVERSTRIKE;
  DocPutKey(doc,'$$',0);
  if (doc->flags&DOCF_IN_DOLLAR && doc->dollar_buf_ptr==1 &&
      !StrCmp(entry->tag,"1234")) {
    DocPutKey(doc,'$$',0);
    if (!(doc->flags&DOCF_IN_DOLLAR) && !doc->dollar_buf_ptr &&
        !StrCmp(entry->tag,"12$$4") && doc->cur_entry==entry && doc->cur_col==3)
      checks|=16;
  }
  DocDel(doc);

  doc=DataKeyDoc("1234",6);
  entry=doc->cur_entry;
  doc->flags|=DOCF_FORM;
  entry->de_flags&=~DOCEF_DEREF_DATA;
  entry->de_flags|=DOCEF_UPDATE_DATA;
  entry->raw_type=RT_I64;
  entry->data=NULL;
  Free(entry->aux_str);
  entry->aux_str=StrNew("%d",doc->mem_task);
  DocPutKey(doc,'9',0);
  if (!StrCmp(entry->tag,"12934") && entry->data(U64)==12934 &&
      doc->cur_col==3 && entry->max_col==5)
    checks|=32;
  DocDel(doc);

  doc=DataKeyDoc("1234",4);
  entry=doc->cur_entry;
  doc->cur_col=0;
  DocPrint(doc,"ab");
  prefix=doc->cur_entry=doc->head.next;
  prefix->max_col=2;
  doc->cur_col=2;
  doc->flags|=DOCF_OVERSTRIKE;
  DocPutKey(doc,'X',0);
  if (prefix->next==entry && !StrCmp(prefix->tag,"ab") &&
      !StrCmp(entry->tag,"X234") && doc->cur_entry==entry && doc->cur_col==1)
    checks|=64;
  DocDel(doc);

  "Data Keys %X DONE\n",checks;
}
DocDataKeyProbe;
