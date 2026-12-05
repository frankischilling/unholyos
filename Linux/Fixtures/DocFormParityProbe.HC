CDoc *FormMoveDoc(U8 *text)
{
  CDoc *doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"%s",text);
  doc->flags|=DOCF_FORM;
  return doc;
}

Bool FormMoveSelected(CDoc *doc)
{
  CDocEntry *entry=doc->head.next;
  while (entry!=doc) {
    if (!(entry->type&(1<<DOCEt_SEL)))
      return FALSE;
    entry=entry->next;
  }
  return TRUE;
}

U0 DocFormParityProbe()
{
  U8 *buttons="$$BT,\"One\"$$gap$$BT,\"Two\"$$gap$$BT,\"Three\"$$";
  U8 *field="$$DA-TRM,A=\"Value:%5d\"$$\nLabel$$BT,\"Next\"$$";
  CDoc *doc=FormMoveDoc(buttons);
  CDocEntry *first,*nl,*label;
  I64 checks=0,enter_sc=0x1C,i,rows;
  U8 *tag;

  doc->cur_entry=doc->head.last;
  doc->cur_col=doc->cur_entry->min_col;
  DocPutKey(doc,0,SC_HOME|SCF_SHIFT);
  if (doc->cur_entry==doc->head.next && FormMoveSelected(doc))
    checks|=1;
  DocDel(doc);

  doc=FormMoveDoc(buttons);
  doc->cur_entry=doc->head.next;
  doc->cur_col=doc->cur_entry->min_col;
  DocPutKey(doc,0,SC_END|SCF_SHIFT);
  if (doc->cur_entry==doc->head.last && FormMoveSelected(doc))
    checks|=2;
  DocDel(doc);

  doc=FormMoveDoc(field);
  doc->flags|=DOCF_OVERSTRIKE;
  first=doc->cur_entry=doc->head.next;
  nl=first->next;
  label=nl->next;
  first->y=nl->y=1;
  label->y=label->next->y=2;
  doc->cur_col=first->min_col;
  DocPutKey(doc,'\n',enter_sc);
  if (doc->cur_entry==label && label->type_u8==DOCT_TEXT &&
      doc->cur_col==label->min_col)
    checks|=4;
  DocDel(doc);

  doc=FormMoveDoc(field);
  first=doc->cur_entry=doc->head.next;
  doc->cur_col=first->min_col;
  DocPutKey(doc,'\n',enter_sc);
  if (doc->head.next!=first && doc->head.next->type_u8==DOCT_NEW_LINE &&
      doc->head.next->next==first && doc->cur_entry==first)
    checks|=8;
  DocDel(doc);

  doc=FormMoveDoc("$$BT,\"row\"$$\n");
  rows=doc->win_task->win_height-1;
  for (i=0;i<rows+2;i++)
    DocPrint(doc,"$$BT,\"row\"$$\n");
  DocTop(doc);
  DocRecalc(doc);
  DocPutKey(doc,0,SC_PAGE_DOWN|SCF_SHIFT);
  if (doc->cur_entry->y==rows && doc->head.next->type&(1<<DOCEt_SEL))
    checks|=16;
  label=doc->head.next;
  while (label!=doc && (label->type_u8!=DOCT_BTTN || label->y<rows))
    label=label->next;
  if (label!=doc) {
    doc->cur_entry=label;
    doc->cur_col=label->min_col;
    doc->x=label->x+doc->cur_col;
    doc->y=label->y;
    DocPutKey(doc,0,SC_PAGE_UP);
    if (doc->cur_entry==doc->head.next)
      checks|=32;
  }
  DocDel(doc);

  doc=FormMoveDoc(buttons);
  doc->cur_entry=doc->head.next;
  DocPutKey(doc,0,SC_INS|SCF_CTRL|SCF_SHIFT);
  if (!(doc->flags&DOCF_OVERSTRIKE)) {
    DocPutKey(doc,0,SC_INS);
    if (doc->flags&DOCF_OVERSTRIKE)
      checks|=64;
  }
  DocDel(doc);

  doc=FormMoveDoc("$$DA+M,A=\"Address:%s\"$$");
  first=doc->head.next;
  first->len=64;
  DocDataFmt(doc,first);
  if (first->data && first->len==MSize(first->data)-2 &&
      first->max_col==9 && !StrCmp(first->tag,"Address:_"))
    checks|=128;
  first->len=4;
  DocDataFmt(doc,first,"road");
  if (first->len==MSize(first->tag)-first->min_col-2 &&
      first->max_col==13 && !StrCmp(first->tag,"Address:road_"))
    checks|=256;
  tag=first->tag;
  DocDataFmt(doc,first,"oak");
  if (first->tag==tag && first->max_col==12 && !StrCmp(first->tag,"Address:oak_"))
    checks|=512;
  DocDel(doc);

  "Form Parity %X DONE\n",checks;
}
DocFormParityProbe;
