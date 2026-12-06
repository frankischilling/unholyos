Bool DocPageRolloverCase(I64 rows,I64 page_len)
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 row;
  Bool ok=TRUE;

  doc->flags|=DOCF_NO_CURSOR;
  if (page_len)
    doc->settings_head.page_len=page_len;
  else
    page_len=66;
  for (row=0;row<rows;row++)
    DocPrint(doc,"row\n");
  DocRecalc(doc);

  entry=doc->head.next;
  for (row=0;row<rows && ok;row++) {
    if (entry==doc || entry->type_u8!=DOCT_TEXT ||
        entry->y!=row || entry->page_line_num!=row%page_len ||
        entry->settings.page_len!=page_len || entry->settings.header ||
        entry->settings.footer)
      ok=FALSE;
    else {
      entry=entry->next;
      if (entry==doc || entry->type_u8!=DOCT_NEW_LINE ||
          entry->y!=row || entry->page_line_num!=row%page_len)
        ok=FALSE;
      else
        entry=entry->next;
    }
  }
  ok=ok && entry==doc && doc->head.y==rows &&
      doc->head.page_line_num==rows%page_len &&
      doc->min_y==0 && doc->max_y==rows;
  DocDel(doc);
  return ok;
}

U0 DocPageRolloverProbe()
{
  I64 checks=0;
  if (DocPageRolloverCase(70,0))
    checks|=1;
  if (DocPageRolloverCase(11,3))
    checks|=2;
  if (DocPageRolloverCase(5,1))
    checks|=4;
  if (DocPageRolloverCase(7,65535))
    checks|=8;
  "Doc page rollover %X DONE\n",checks;
}
DocPageRolloverProbe;
