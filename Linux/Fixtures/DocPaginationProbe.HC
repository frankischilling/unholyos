#define DPG_BREAK (SCF_CTRL|0x1C)

CDocEntry *DocPageTag(CDoc *doc,U8 *name)
{
  CDocEntry *entry=doc->head.next;
  while (entry!=doc) {
    if (entry->tag && StrMatch(name,entry->tag))
      return entry;
    entry=entry->next;
  }
  return doc;
}

U0 DocPageAt(CDoc *doc,U8 *tag,I64 col)
{
  doc->cur_entry=DocPageTag(doc,tag);
  doc->cur_col=col;
  DocRecalc(doc);
}

Bool DocPageSaved(CDoc *doc,U8 *expected,I64 page_breaks=0)
{
  I64 size;
  U8 *actual=DocSave(doc,&size);
  Bool okay=actual && !StrCmp(actual,expected) &&
      size==StrLen(expected)-3*page_breaks;
  Free(actual);
  return okay;
}

U0 DocPaginationProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*a,*b,*c;
  I64 bits=0,desc=0;
  I64 data=0x04030201;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"alphaomega");
  DocPageAt(doc,"alphaomega",5);
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK|SCF_KEY_DESC);
  if (keydev.desc && !StrCmp(keydev.desc,"Char  /Page Break"))
    desc=1;
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK);
  if (desc && DocPageSaved(doc,"alpha$$PB$$omega",1) &&
      DocPageTag(doc,"omega")->y==66)
    bits|=1;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"alphaomega");
  DocPageAt(doc,"alphaomega",5);
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK|SCF_SHIFT|SCF_KEY_DESC);
  desc=keydev.desc && !StrCmp(keydev.desc,"Char  /Return");
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK|SCF_SHIFT);
  if (desc && DocPageSaved(doc,"alpha\nomega"))
    bits|=2;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR|DOCF_OVERSTRIKE;
  DocPrint(doc,"top\nbottom");
  DocPageAt(doc,"top",2);
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK);
  if (doc->cur_entry==DocPageTag(doc,"bottom") && !doc->cur_col &&
      DocPageSaved(doc,"top\nbottom"))
    bits|=4;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPutKey(doc,'$$');
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK);
  if (DocPageSaved(doc,""))
    bits|=8;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$HX,4,2$$");
  if (entry) {
    entry->data=&data;
    doc->cur_entry=entry;
    doc->cur_col=4;
    DocPutKey(doc,CH_CTRLJ,DPG_BREAK);
    if (doc->cur_col==5 && data.u8[0]==CH_CTRLJ && data.u8[1]==2 &&
        doc->head.next==entry && entry->next==doc)
      bits|=16;
  }
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"$$PL,6$$$$HD,1$$$$FO,1$$Row A\nRow B\nRow C\nRow D\nRow E");
  DocRecalc(doc);
  a=DocPageTag(doc,"Row A");
  b=DocPageTag(doc,"Row D");
  c=DocPageTag(doc,"Row E");
  if (a->y==1 && b->y==4 && c->y==7 &&
      a->page_line_num==1 && b->page_line_num==4 && c->page_line_num==1)
    bits|=32;
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"$$PL+WR,-3$$$$RM+WR,2$$left");
  DocRecalc(doc);
  entry=DocPageTag(doc,"left");
  if (entry->settings.page_len==doc->win_task->win_height-3 &&
      entry->settings.right_margin==doc->win_task->win_width-3)
    bits|=64;
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"$$PL,6$$$$HD,1$$$$FO,1$$start$$CM,0,4$$shifted$$PB$$new page");
  DocRecalc(doc);
  a=DocPageTag(doc,"start");
  b=DocPageTag(doc,"shifted");
  c=DocPageTag(doc,"new page");
  if (a->y==1 && b->y==7 && c->y==13 && c->page_line_num==1)
    bits|=128;
  if (sizeof(CDocSettings)==24 && offset(CDocSettings.page_len)==10 &&
      offset(CDocSettings.header)==12 && offset(CDocSettings.footer)==14 &&
      a->settings.page_len==6 && a->settings.header==1 && a->settings.footer==1 &&
      doc->settings_head.page_len==66 && doc->page_line_num==1)
    bits|=256;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR|DOCF_PLAIN_TEXT;
  DocPrint(doc,"alphaomega");
  DocPageAt(doc,"alphaomega",5);
  DocPutKey(doc,CH_CTRLJ,DPG_BREAK);
  if (DocPageSaved(doc,"alpha$$PB$$omega",1))
    bits|=512;
  DocDel(doc);
  "Page Keys %X\n",bits;
}

U0 DocPageKeyOpen()
{
  CDoc *doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"$$PL,6$$$$HD,1$$$$FO,1$$PageStartPageEnd");
  DocPageAt(doc,"PageStart",9);
  "Page edit %d\n",DocEd(doc,DOF_DONT_HOME) &&
      DocPageSaved(doc,"$$PL,6$$$$HD,1$$$$FO,1$$PageStart$$PB$$PageEnd",1);
  DocDel(doc);
}

DocPaginationProbe;
