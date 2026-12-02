U0 DocPageProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 i,checks=0,rows=doc->win_task->win_height-1;
  for (i=0;i<rows*2+4;i++)
    DocPrint(doc,"row\n");
  DocTop(doc);
  DocRecalc(doc);
  DocPutKey(doc,0,SC_PAGE_DOWN|SCF_SHIFT);
  if (doc->cur_entry->y==rows && doc->head.next->type&DOCET_SEL)
    checks|=1;
  entry=doc->cur_entry;
  DocPutKey(doc,0,SC_PAGE_UP|SCF_CTRL);
  if (doc->cur_entry==entry)
    checks|=2;
  DocPutKey(doc,0,SC_PAGE_UP);
  if (doc->cur_entry->y==doc->head.next->y)
    checks|=4;
  DocPutKey(doc,0,SC_END|SCF_CTRL);
  if (doc->cur_entry!=doc)
    checks|=8;
  DocPutKey(doc,0,SC_CURSOR_DOWN|SCF_CTRL|SCF_SHIFT);
  if (doc->cur_entry==doc && doc->head.next->type&DOCET_SEL &&
      doc->head.last->type&DOCET_SEL)
    checks|=16;
  DocTop(doc);
  DocPutKey(doc,0,SC_END);
  if (doc->cur_entry==doc && !(doc->head.next->type&DOCET_SEL) &&
      !(doc->head.last->type&DOCET_SEL))
    checks|=256;
  DocPutKey(doc,0,SC_CURSOR_DOWN|SCF_CTRL|SCF_SHIFT|SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Edit/GoTo Doc End, Sel"))
    checks|=512;
  DocPutKey(doc,0,SC_PAGE_DOWN|SCF_SHIFT|SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Edit/Page Down, Sel"))
    checks|=32;

  DocRst(doc,TRUE);
  DocPrint(doc,"top\n$$HX,4096,4$$\ntail\n");
  DocTop(doc);
  DocRecalc(doc);
  for (entry=doc->head.next;entry!=doc;entry=entry->next)
    if (entry->type_u8==DOCT_HEX_ED)
      break;
  if (entry!=doc && entry->hex_ed_width==4) {
    doc->cur_entry=entry;
    doc->cur_col=0;
    DocPutKey(doc,0,SC_PAGE_DOWN);
    if (doc->cur_entry==entry && doc->cur_col==rows*12)
      checks|=64;
    DocPutKey(doc,0,SC_PAGE_UP);
    if (doc->cur_entry==entry && !doc->cur_col)
      checks|=128;
    doc->flags|=DOCF_FORM;
    DocPutKey(doc,0,SC_END);
    if (doc->cur_entry==entry && doc->cur_col==entry->min_col)
      checks|=1024;
  }
  DocDel(doc);
  "Doc page %X\n",checks;
}
DocPageProbe;
