// Terry A. Davis's Adam/DolDoc/DocFind.HC and DocGet.HC.
I64 FilterRows(CDoc *doc)
{
  CDocEntry *e;
  I64 mask=0,i=0;
  for (e=doc->head.next;e!=doc;e=e->next) {
    if (e->type&DOCET_SEL) return -1;
    if (e->type_u8==DOCT_TEXT) {
      if (!(e->de_flags&DOCEF_FILTER_SKIP)) mask|=1<<i;
      i++;
    }
  }
  return mask;
}

U0 DocFilterProbe()
{
  CDoc *doc=DocNew;
  CEdFindText *f=doc->find_replace;
  CDocEntry *e;
  I64 mask=0,i;
  DocPrint(doc,"A redder\nB start\nC RED RED\nD middle\nE end\nF red\nG tail\nH last\n");
  DocTop(doc);
  DocRecalc(doc);
  MemSet(f,0,sizeof(CEdFindText));
  StrCpy(f->find_text,"red");
  f->whole_labels=TRUE;
  f->filter_lines=2;
  EdSelAll(doc,TRUE);
  DocLock(doc);
  if (EdFindReplace(doc)==2 && FilterRows(doc)==0x7E) mask|=1;
  if (doc->owning_task==Fs && f->filter_lines==2) mask|=2;
  f->filter_lines=1;
  StrCpy(f->find_text,"end");
  if (EdFindReplace(doc)==1 && FilterRows(doc)==16) mask|=4;
  StrCpy(f->find_text,"last");
  if (!EdFindReplace(doc) && !FilterRows(doc)) mask|=8;
  EdUndoFilter(doc);
  if (!f->filter_lines && FilterRows(doc)==255 && doc->owning_task==Fs) mask|=16;
  DocUnlock(doc);
  DocRecalc(doc);
  StrCpy(f->find_text,"red");
  f->filter_lines=1;
  f->match_case=TRUE;
  if (EdFindReplace(doc)==1 && FilterRows(doc)==32 && !doc->owning_task) mask|=32;
  EdUndoFilter(doc);
  DocRecalc(doc);
  f->whole_labels=FALSE;
  f->filter_lines=3;
  if (EdFindReplace(doc)==2 && FilterRows(doc)==255) mask|=64;
  EdUndoFilter(doc);
  DocRecalc(doc);
  f->filter_lines=-1;
  if (EdFindReplace(doc)==2 && !FilterRows(doc)) mask|=128;
  EdUndoFilter(doc);
  if (!doc->owning_task && !f->filter_lines && FilterRows(doc)==255) mask|=256;
  DocRecalc(doc);
  StrCpy(f->find_text,"RED");
  f->filter_lines=4;
  // The search stops at intervening rows, even if a later one is in range.
  i=0;
  for (e=doc->head.next;e!=doc;e=e->next) {
    if (i==1) e->y=100;
    if (i==3) e->y=-100;
    if (e->type_u8==DOCT_NEW_LINE) i++;
  }
  if (EdFindReplace(doc)==1 && FilterRows(doc)==14) mask|=512;
  EdUndoFilter(doc);
  DocRecalc(doc);
  f->filter_lines=I64_MIN;
  if (EdFindReplace(doc)==1 && FilterRows(doc)==0xFC) mask|=1024;
  EdUndoFilter(doc);
  DocDel(doc);
  "Filter API %X DONE\n",mask;
}

DocFilterProbe;
