U0 DocPlainToggleProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  U8 *st,*before,*after,*link="$$LK,\"Visible\",A=\"FI:::/Doc/Start.DD\"$$";
  I64 bits=0,a,b;

  doc->flags|=DOCF_COLOR_NAMES|DOCF_NO_CURSOR;
  DocPrint(doc,"a$$RED$$b$$FG$$\n");
  before=DocSave(doc,&a);
  DocPutKey(doc,CH_CTRLT,SCF_CTRL|0x14);
  st=DocScanLine(doc,doc->head.next);
  if (doc->flags&DOCF_PLAIN_TEXT && st && StrFind("RED",st))
    bits|=1;
  Free(st);
  DocPutKey(doc,CH_CTRLT,SCF_CTRL|0x14);
  after=DocSave(doc,&b);
  if (!(doc->flags&DOCF_PLAIN_TEXT) && a==b && !MemCmp(before,after,a))
    bits|=2;
  Free(before);
  Free(after);
  DocDel(doc);

  doc=DocNew;
  DocLoad(doc,link,StrLen(link));
  entry=doc->head.next;
  doc->cur_entry=entry;
  doc->cur_col=entry->min_col;
  DocPutKey(doc,CH_CTRLT,SCF_CTRL|SCF_SHIFT|0x14);
  entry=doc->head.next;
  if (entry->type_u8==DOCT_TEXT && entry->tag &&
      StrFind("LK",entry->tag) && StrFind("Visible",entry->tag)) {
    bits|=4;
    doc->cur_entry=entry;
    doc->cur_col=entry->min_col+3;
    DocPutKey(doc,CH_CTRLT,SCF_CTRL|SCF_SHIFT|0x14);
    entry=doc->head.next;
    if (entry->type_u8==DOCT_LINK && entry->tag && !StrCmp(entry->tag,"Visible"))
      bits|=8;
  }
  doc->flags|=DOCF_FORM;
  DocPutKey(doc,CH_CTRLT,SCF_CTRL|0x14);
  if (!(doc->flags&DOCF_PLAIN_TEXT))
    bits|=16;
  DocDel(doc);
  "Plain Toggle %X\n",bits;
}
DocPlainToggleProbe;
