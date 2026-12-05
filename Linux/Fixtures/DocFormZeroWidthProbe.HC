U0 DocFormZeroWidthProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 checks=0;
  doc->flags|=DOCF_NO_CURSOR;
  entry=DocPrint(doc,"%s","$$DA-P,A=\"Value:%d\"$$");
  entry->raw_type=RT_I0;
  entry->data=0x1234;
  DocDataFmt(doc,entry);
  if (entry->tag && !StrCmp(entry->tag,"Value:0_") && entry->max_col==8 &&
      entry->data(U64)==0x1234)
    checks|=1;

  entry->raw_type=RT_U0;
  DocDataFmt(doc,entry);
  if (entry->tag && !StrCmp(entry->tag,"Value:0_") && entry->max_col==8 &&
      entry->data(U64)==0x1234)
    checks|=2;

  Free(entry->tag);
  entry->tag=StrNew("Value:1234_",doc->mem_task);
  entry->len=2;
  entry->min_col=6;
  DocDataScan(doc,entry);
  if (!StrCmp(entry->tag,"Value:12") && entry->data(U64)==0x1234)
    checks|=4;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  entry=DocPrint(doc,"$$CB,\"Check\"$$");
  entry->raw_type=RT_U0;
  entry->de_flags&=~DOCEF_DEREF_DATA;
  entry->de_flags|=DOCEF_CHECKED_COLLAPSED;
  entry->data=0x1234;
  DocDataFmt(doc,entry);
  if (!(entry->de_flags&DOCEF_CHECKED_COLLAPSED)) {
    entry->de_flags|=DOCEF_CHECKED_COLLAPSED;
    DocDataScan(doc,entry);
    if (entry->data(U64)==0x1234)
      checks|=8;
  }
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  entry=DocPrint(doc,"%s","$$DA,A=\"Value:%d\"$$");
  entry->raw_type=RT_U0;
  entry->de_flags|=DOCEF_DEREF_DATA;
  entry->data=NULL;
  Free(entry->tag);
  entry->tag=StrNew("Value:13_",doc->mem_task);
  entry->len=1;
  DocDataFmt(doc,entry);
  DocDataScan(doc,entry);
  if (!entry->data && !StrCmp(entry->tag,"Value:13_"))
    checks|=16;
  DocDel(doc);

  "Form Zero Width %X DONE\n",checks;
}
DocFormZeroWidthProbe;
