U8 *DocColumnLiveTag(CDoc *,CDocEntry *,CTask *mem_task)
{
  return StrNew("longer",mem_task);
}

U0 DocColumnPartial(CDoc *doc)
{
  F64 fps=winmgr.fps;
  winmgr.fps=30.0;
  doc->updates_cnt=1;
  doc->flags&=~(DOCF_DO_FULL_REFRESH|DOCF_BWD_MOVEMENT);
  DocRecalc(doc,RECALCt_TO_SCRN);
  winmgr.fps=fps;
}

U0 DocColumnRefreshProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*anchor,*child;
  I64 checks=0,data=0x04030201;
  DocPrint(doc,"abc$$AN,\"anchor\"$$");
  entry=doc->head.next;
  anchor=entry->next;
  DocRecalc(doc);
  entry->tag[1]=0;
  DocColumnPartial(doc);
  if (entry->max_col==3 && anchor->x==3)
    checks|=1;
  DocRecalc(doc);
  if (entry->max_col==1 && anchor->max_col==6 && anchor->x==1)
    checks|=2;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$CB,\"Check\"$$");
  entry->de_flags&=~DOCEF_REFRESH_DATA;
  entry->de_flags|=DOCEF_CHECKED_COLLAPSED;
  DocRecalc(doc);
  if (entry->max_col==2 && !StrNCmp(entry->tag,"[X]",3))
    checks|=4;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$BT,\"button\"$$");
  entry->de_flags&=~DOCEF_TAG;
  Free(entry->tag);
  entry->tag=NULL;
  DocRecalc(doc);
  if (entry->max_col==1)
    checks|=8;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$BT+TC,\"button\"$$");
  entry->tag_cb=&DocColumnLiveTag;
  doc->cur_entry=entry;
  doc->cur_col=99;
  DocColumnPartial(doc);
  if (entry->max_col==6 && doc->cur_col==5 && !StrCmp(entry->tag,"longer"))
    checks|=16;
  DocRecalc(doc);
  if (entry->max_col==1)
    checks|=32;
  DocDel(doc);

  doc=DocNew;
  entry=DocPrint(doc,"$$HX,4,2$$");
  entry->data=&data;
  DocRecalc(doc);
  entry->len=2;
  DocColumnPartial(doc);
  if (entry->max_col==12)
    checks|=64;
  DocRecalc(doc);
  if (entry->max_col==6)
    checks|=128;
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"$$TR,\"Tree\"$$\n$$ID,2$$Child\n$$ID,-2$$");
  entry=doc->head.next;
  child=entry->next->next;
  entry->de_flags&=~DOCEF_CHECKED_COLLAPSED;
  DocRecalc(doc);
  entry->de_flags|=DOCEF_CHECKED_COLLAPSED;
  DocColumnPartial(doc);
  if (child->type_u8==DOCT_INDENT && !(child->de_flags&DOCEF_SKIP)) {
    DocRecalc(doc);
    if (child->de_flags&DOCEF_SKIP)
      checks|=256;
  }
  DocDel(doc);
  "Doc column refresh %X DONE\n",checks;
}
DocColumnRefreshProbe;
