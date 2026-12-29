// Terry A. Davis's Adam/DolDoc/DocRecalc.HC, rc_skip and same_win.
U0 DocSkipRun()
{
  CDoc *doc=DocNew;
  CDocEntry *e,*first,*focus,*last,*b;
  I64 bits=0,i,n;

  DocPrint(doc,"first\nvisible\nlast");
  b=doc->head.last;
  doc->cur_entry=b->last;
  for (i=0;i<12288;i++) {
    e=DocEntryNewBase(doc,DOCT_TAB);
    if (i&1) e->de_flags|=DOCEF_FILTER_SKIP;
    else e->de_flags|=DOCEF_SKIP;
    if (!i) first=e;
    if (i==511) focus=e;
    DocInsEntry(doc,e);
  }
  last=e;
  doc->cur_entry=focus;
  doc->cur_col=1;
  doc->old_cur_col=5;
  DocRecalc(doc);
  if (doc->cur_entry==last->next && !doc->cur_col &&
      doc->old_cur_entry==doc->cur_entry) bits|=1;
  if (doc->old_cur_col==5) bits|=2;
  if (!b->x && b->y==2 && doc->max_y==2) bits|=4;
  e=first;
  n=0;
  while (e!=last->next) {
    if (e->x==7 && e->y==1 && e->page_line_num==1 &&
        e->type.u8[1]==first->last->type.u8[1] &&
        !MemCmp(&e->settings,&first->last->settings,sizeof(CDocSettings)) &&
        e->de_flags&(DOCEF_SKIP|DOCEF_FILTER_SKIP)) n++;
    e=e->next;
  }
  if (n==12288) bits|=8;
  doc->cur_entry=b;
  doc->cur_col=3;
  DocRecalc(doc);
  if (doc->old_cur_entry==b && doc->old_cur_col==5 && doc->cur_col==3)
    bits|=16;
  b->de_flags|=DOCEF_FILTER_SKIP;
  DocRecalc(doc);
  if (doc->cur_entry==doc && !doc->cur_col) bits|=32;
  DocDel(doc);
  "Doc skip run %X DONE\n",bits;
}
DocSkipRun;
