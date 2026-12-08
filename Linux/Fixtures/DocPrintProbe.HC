I64 doc_print_cb_calls;
Bool DocPrintProbeCB(CDoc *,U8 *data,U8 *st)
{
  if (!StrCmp(data,"payload") && !StrCmp(st,"callback 31"))
    doc_print_cb_calls++;
  return TRUE;
}

U0 DocPrintProbe()
{
  CDoc *doc=DocNew,*old_put=Fs->put_doc;
  CDocEntry *entry;
  U8 *src;
  I64 checks=0,cursors=0;

  DocPrintPartial(doc,"part:%d $$FG,",17);
  if (doc->flags&DOCF_IN_DOLLAR)
    checks|=1;
  DocPrintPartial(doc,"%d$$tail",RED);
  src=DocSave(doc);
  if (!(doc->flags&DOCF_IN_DOLLAR) && StrMatch("part:17 $$FG,4$$tail",src))
    checks|=2;
  Free(src);
  DocDel(doc);

  doc=DocNew;
  DocPrintPartial(doc,"alphaomega");
  doc->cur_col=5;
  DocPrintPartial(doc,"%s","-");
  if (!StrCmp(doc->cur_entry->tag,"alpha-omega") && doc->cur_col==6)
    checks|=4;
  doc_print_cb_calls=0;
  doc->user_put_s=&DocPrintProbeCB;
  doc->user_put_data="payload";
  DocPrintPartial(doc,"callback %d",31);
  if (doc_print_cb_calls==1 && !StrCmp(doc->cur_entry->tag,"alpha-omega"))
    checks|=8;
  DocDel(doc);

  doc=DocNew;
  doc->flags&=~DOCF_NO_CURSOR;
  DocPrintAtomic(doc,"before%c$$FG,2$$after",CH_CURSOR);
  entry=doc->head.next;
  while (entry!=doc) {
    if (entry->type_u8==DOCT_CURSOR)
      cursors++;
    entry=entry->next;
  }
  src=DocSave(doc);
  if (!cursors && !(doc->flags&DOCF_NO_CURSOR) &&
      StrMatch("before$$FG,2$$after",src))
    checks|=16;
  Free(src);
  DocDel(doc);

  doc=DocNew;
  Fs->put_doc=doc;
  "%s","stdout $$FG,";
  "%s","2$$rest";
  Fs->put_doc=old_put;
  src=DocSave(doc);
  if (StrMatch("stdout $$FG,2$$rest",src))
    checks|=32;
  Free(src);
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_FORM;
  Fs->put_doc=doc;
  "%s","$$LM,4$$$$BT,\"Pick";
  "%s","\",LE=1$$";
  Fs->put_doc=old_put;
  entry=doc->head.next;
  if (entry->type_u8==DOCT_LEFT_MARGIN &&
      entry->next->type_u8==DOCT_BTTN &&
      !StrCmp(entry->next->tag,"Pick") && !(doc->flags&DOCF_IN_DOLLAR))
    checks|=64;
  DocDel(doc);

  "Doc print variants %X DONE\n",checks;
}

DocPrintProbe;
