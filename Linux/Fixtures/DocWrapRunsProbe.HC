CDoc *DWRPair()
{
  CDoc *doc=DocNew;
  DocPrint(doc,"a$$HC,\"|\"$$b");
  DocEntryDel(doc,doc->head.next->next);
  return doc;
}

I64 DWRChunks(Bool narrow)
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*next;
  I64 i,runs=0,len;
  U8 chunk[65];

  if (narrow)
    DocPrint(doc,"$$LM,10$$$$RM,63$$");
  else
    DocPrint(doc,"$$RM,79$$");
  MemSet(chunk,'x',64);
  chunk[64]=0;
  for (i=0;i<6;i++)
    DocPrint(doc,"%s$$HC,\"|\"$$",chunk);
  for (entry=doc->head.next;entry!=doc;entry=next) {
    next=entry->next;
    if (entry->type_u8==DOCT_HTML_CODE)
      DocEntryDel(doc,entry);
  }
  DocRecalc(doc);
  for (entry=doc->head.next;entry!=doc;entry=entry->next)
    if (entry->type_u8==DOCT_TEXT) {
      len=StrLen(entry->tag);
      if (len!=192-64*narrow)
        break;
      runs++;
    }
  DocDel(doc);
  return runs;
}

U0 DocWrapRunsProbe()
{
  CDoc *doc=DWRPair;
  CDocEntry *a=doc->head.next,*b=a->next;
  I64 checks=0;

  a->type=(a->type&~0xFF00)|RED<<8;
  b->type=(b->type&~0xFF00)|BLUE<<8;
  DocRecalc(doc);
  if (a->next==b)
    checks|=1;
  DocDel(doc);

  doc=DWRPair;
  a=doc->head.next;
  b=a->next;
  a->de_flags|=DOCEF_HOLD;
  b->de_flags=a->de_flags;
  b->type=a->type;
  doc->cur_entry=b;
  doc->cur_col=0;
  DocRecalc(doc);
  if (a->next==doc && !StrCmp(a->tag,"ab") &&
      doc->cur_entry==a && doc->cur_col==1 && a->de_flags&DOCEF_HOLD)
    checks|=2;
  DocDel(doc);
  if (DWRChunks(FALSE)==2)
    checks|=4;
  if (DWRChunks(TRUE)==3)
    checks|=8;
  "Doc wrap runs %X DONE\n",checks;
}

DocWrapRunsProbe;
