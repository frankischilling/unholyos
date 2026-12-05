CDoc *DPPNew()
{
  CDoc *doc=DocNew;
  DocPrint(doc,"x$$HC,\"|\"$$yy");
  return doc;
}

U8 *DPPEmptyTag(CDoc *,CDocEntry *,CTask *mem_task)
{
  return StrNew("",mem_task);
}

U0 DocPruneProbe()
{
  I64 checks=0;
  CDoc *doc=DPPNew;
  CDocEntry *entry=doc->head.next,*html=entry->next,*tail=html->next;
  F64 fps=winmgr.fps;

  entry->tag[0]=0;
  doc->cur_entry=entry;
  DocRecalc(doc);
  if (doc->head.next==html && html->last==doc && doc->cur_entry==html)
    checks|=1;
  DocDel(doc);

  doc=DPPNew;
  entry=doc->head.next;
  entry->de_flags|=DOCEF_HOLD;
  entry->tag[0]=0;
  DocRecalc(doc);
  if (doc->head.next==entry)
    checks|=2;
  DocDel(doc);

  doc=DPPNew;
  entry=doc->head.next;
  html=entry->next;
  tail=html->next;
  entry->tag[0]=0;
  html->de_flags|=DOCEF_FILTER_SKIP;
  tail->min_col=1;
  doc->cur_entry=entry;
  doc->cur_col=0;
  DocRecalc(doc);
  if (doc->head.next==html && html->next==tail &&
      doc->cur_entry==tail && doc->cur_col==1)
    checks|=4;
  DocDel(doc);

  doc=DPPNew;
  entry=doc->head.next;
  html=entry->next;
  tail=html->next;
  entry->tag[0]=0;
  html->de_flags|=DOCEF_SKIP;
  tail->de_flags|=DOCEF_NO_CLICK_ON;
  tail->min_col=1;
  doc->cur_entry=entry;
  doc->x=doc->y=0;
  DocRecalc(doc,RECALCt_FIND_CURSOR);
  if (doc->head.next==html && doc->cur_entry==tail && doc->cur_col==1)
    checks|=8;
  DocDel(doc);

  doc=DPPNew;
  entry=doc->head.next;
  html=entry->next;
  entry->tag[0]=0;
  doc->flags&=~(DOCF_DO_FULL_REFRESH|DOCF_BWD_MOVEMENT);
  doc->updates_cnt=1;
  winmgr.fps=30.0;
  DocRecalc(doc,RECALCt_TO_SCRN);
  if (doc->head.next==entry) {
    doc->updates_cnt=4;
    DocRecalc(doc,RECALCt_TO_SCRN);
    if (doc->head.next==html)
      checks|=16;
  }
  winmgr.fps=fps;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$TX+TC,\"x\"$$");
  if (entry) {
    entry->tag_cb=&DPPEmptyTag;
    DocRecalc(doc);
    if (doc->head.next==entry && !*entry->tag)
      checks|=32;
  }
  DocDel(doc);

  doc=DPPNew;
  entry=doc->head.next;
  html=entry->next;
  U8 *untagged=entry->tag;
  entry->de_flags&=~DOCEF_TAG;
  DocRecalc(doc);
  if (doc->head.next==html && !html->x)
    checks|=64;
  if (doc->head.next==entry)
    entry->de_flags|=DOCEF_TAG;
  else
    Free(untagged);
  DocDel(doc);
  "Doc prune %X DONE\n",checks;
}

DocPruneProbe;
