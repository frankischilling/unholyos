CDoc *SpecialTextDoc(U8 *text="abcd")
{
  CDoc *doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"%s",text);
  doc->cur_entry=doc->head.next;
  doc->cur_entry->max_col=4;
  doc->cur_col=2;
  return doc;
}

Bool SpecialKeySplit(CDoc *doc,CDocEntry *entry,I64 type)
{
  CDocEntry *inserted=entry->next,*suffix=inserted->next;
  return inserted!=doc && inserted->type_u8==type && suffix!=doc &&
         !StrCmp(entry->tag,"ab") && !StrCmp(suffix->tag,"cd") &&
         doc->cur_entry==suffix && !doc->cur_col;
}

U0 DocSpecialTextProbe()
{
  CDoc *doc=SpecialTextDoc;
  CDocEntry *entry=doc->cur_entry,*button;
  I64 checks=0;
  U8 *st;

  DocPutKey(doc,'$$',0);
  if (doc->flags&DOCF_IN_DOLLAR && doc->dollar_buf_ptr==1 &&
      entry->next==doc && !StrCmp(entry->tag,"abcd")) {
    DocPutKey(doc,'$$',0);
    if (!(doc->flags&DOCF_IN_DOLLAR) && !doc->dollar_buf_ptr &&
        entry->next==doc && !StrCmp(entry->tag,"ab$$cd") &&
        entry->max_col==5 && doc->cur_entry==entry && doc->cur_col==3)
      checks|=1;
  }
  DocDel(doc);

  doc=SpecialTextDoc;
  entry=doc->cur_entry;
  doc->flags|=DOCF_PLAIN_TEXT_TABS;
  DocPutKey(doc,'\t',SC_TAB);
  if (SpecialKeySplit(doc,entry,DOCT_TAB))
    checks|=2;
  DocDel(doc);

  doc=SpecialTextDoc;
  entry=doc->cur_entry;
  doc->flags|=DOCF_OVERSTRIKE;
  DocPutKey(doc,'\t',SC_TAB);
  if (entry->next==doc && !StrCmp(entry->tag,"abcd") &&
      doc->cur_entry==entry && doc->cur_col==2)
    checks|=4;
  DocDel(doc);

  doc=SpecialTextDoc;
  entry=doc->cur_entry;
  doc->flags|=DOCF_OVERSTRIKE;
  DocPutKey(doc,'$$',0);
  DocPutKey(doc,'$$',0);
  if (entry->next==doc && !StrCmp(entry->tag,"ab$$d") &&
      entry->max_col==4 && doc->cur_entry==entry && doc->cur_col==3)
    checks|=8;
  DocDel(doc);

  doc=SpecialTextDoc;
  entry=doc->cur_entry;
  st="$$FG,4$$";
  while (*st)
    DocPutKey(doc,*st++,0);
  if (!(doc->flags&DOCF_IN_DOLLAR) && !doc->dollar_buf_ptr &&
      SpecialKeySplit(doc,entry,DOCT_FOREGROUND))
    checks|=16;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"$$BT,\"One\"$$gap$$BT,\"Two\"$$gap$$BT,\"Three\"$$");
  entry=doc->cur_entry=doc->head.next->next->next;
  button=entry->next->next;
  doc->flags|=DOCF_FORM;
  doc->cur_col=entry->min_col;
  DocPutKey(doc,'\t',SC_TAB|SCF_SHIFT);
  if (entry->type_u8==DOCT_BTTN && button->type_u8==DOCT_BTTN &&
      doc->cur_entry==button && doc->cur_col==button->min_col)
    checks|=32;
  DocDel(doc);

  doc=SpecialTextDoc("abcd$$BT,\"One\"$$");
  entry=doc->cur_entry;
  doc->flags|=DOCF_FORM;
  DocPutKey(doc,'\t',SC_TAB);
  if (SpecialKeySplit(doc,entry,DOCT_TAB))
    checks|=64;
  DocDel(doc);

  doc=SpecialTextDoc("abcd$$BT,\"One\"$$");
  entry=doc->cur_entry;
  button=entry->next;
  doc->flags|=DOCF_FORM|DOCF_OVERSTRIKE;
  DocPutKey(doc,'\t',SC_TAB);
  if (entry->next==button && button->type_u8==DOCT_BTTN &&
      doc->cur_entry==button && doc->cur_col==button->min_col)
    checks|=128;
  DocDel(doc);

  "Special Keys %X DONE\n",checks;
}
DocSpecialTextProbe;
