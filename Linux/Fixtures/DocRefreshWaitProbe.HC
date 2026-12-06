CDoc *doc_refresh_wait_doc;
I64 doc_refresh_wait_state,doc_refresh_wait_release;

U0 DocRefreshWaitOwner(I64)
{
  DocLock(doc_refresh_wait_doc);
  doc_refresh_wait_state=1;
  while (!doc_refresh_wait_release)
    Yield;
  if (doc_refresh_wait_release==2)
    doc_refresh_wait_doc->doc_signature=0;
  DocUnlock(doc_refresh_wait_doc);
  doc_refresh_wait_state=2;
}

U0 DocRefreshWaitStart()
{
  doc_refresh_wait_state=0;
  doc_refresh_wait_release=0;
  Spawn(&DocRefreshWaitOwner,0,"Doc refresh lock holder",Gs->num);
  while (!doc_refresh_wait_state)
    Yield;
}

U0 DocRefreshWaitFinish()
{
  if (!doc_refresh_wait_release)
    doc_refresh_wait_release=1;
  while (doc_refresh_wait_state!=2)
    Yield;
}

U0 DocRefreshWaitProbe()
{
  CDoc *doc=doc_refresh_wait_doc=DocNew;
  I64 checks=0,flags=GetRFlags,jiffies,elapsed,i,updates;
  I64 cursor_mode=RECALCt_TO_SCRN|RECALCF_HAS_CURSOR;
  F64 fps=winmgr.fps;
  Bool refreshed;

  doc->flags|=DOCF_HIDE_CURSOR;
  DocPrint(doc,"Content");
  DocRefreshWaitStart;
  CLI
  doc_refresh_wait_release=1;
  refreshed=DocRecalc(doc,RECALCt_TO_SCRN);
  SetRFlags(flags);
  DocRefreshWaitFinish;
  if (refreshed && doc->updates_cnt==1 && !doc->owning_task)
    checks|=1;

  DocRefreshWaitStart;
  updates=doc->updates_cnt;
  jiffies=cnts.jiffies;
  refreshed=DocRecalc(doc,RECALCt_TO_SCRN);
  elapsed=cnts.jiffies-jiffies;
  if (!refreshed && elapsed>=JIFFY_FREQ/250 &&
      doc->updates_cnt==updates && doc_refresh_wait_state==1)
    checks|=2;
  DocRefreshWaitFinish;
  if (DocRecalc(doc,RECALCt_TO_SCRN) && doc->updates_cnt==updates+1)
    checks|=4;

  DocLock(doc);
  if (DocRecalc(doc,RECALCt_TO_SCRN) && doc->owning_task==Fs &&
      Bt(&doc->locked_flags,DOClf_LOCKED))
    checks|=8;
  DocUnlock(doc);

  DocRefreshWaitStart;
  updates=doc->updates_cnt;
  CLI
  doc_refresh_wait_release=2;
  refreshed=DocRecalc(doc,RECALCt_TO_SCRN);
  SetRFlags(flags);
  if (!refreshed && !doc->doc_signature && doc->updates_cnt==updates)
    checks|=16;
  DocRefreshWaitFinish;
  doc->doc_signature=DOC_SIGNATURE_VAL;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_HIDE_CURSOR;
  for (i=0;i<80;i++)
    DocPrint(doc,"%02d line\n",i);
  DocBottom(doc);
  doc->top_line_num=0;
  winmgr.fps=30.0;
  doc->updates_cnt=0;
  DocRecalc(doc,cursor_mode);
  if (doc->flags&DOCF_MORE)
    checks|=32;
  doc->top_line_num=doc->max_y-Fs->win_height+1;
  doc->updates_cnt=1;
  DocRecalc(doc,cursor_mode);
  if (doc->flags&DOCF_MORE)
    checks|=64;
  doc->updates_cnt=0;
  DocRecalc(doc,cursor_mode);
  if (!(doc->flags&DOCF_MORE))
    checks|=128;
  winmgr.fps=fps;
  DocDel(doc);
  "Doc refresh wait %X DONE\n",checks;
}
DocRefreshWaitProbe;
