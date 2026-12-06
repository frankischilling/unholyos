CDoc *DocOffscreenRefreshProbeNew()
{
  CDoc *doc=DocNew;
  I64 row;
  doc->flags|=DOCF_NO_CURSOR;
  for (row=0;row<75;row++)
    DocPrint(doc,"row %02d\n",row);
  DocRecalc(doc);
  doc->top_line_num=40;
  return doc;
}

U0 DocOffscreenRefreshProbePartial(CDoc *doc)
{
  doc->updates_cnt=1;
  doc->flags&=~(DOCF_DO_FULL_REFRESH|DOCF_BWD_MOVEMENT);
  DocRecalc(doc,RECALCt_TO_SCRN);
}

U0 DocOffscreenRefreshProbe()
{
  CDoc *doc;
  CDocEntry *entry,*next;
  U32 *cell,saved;
  I64 checks=0;
  I64 sx=Fs->scroll_x,sy=Fs->scroll_y;
  F64 fps=winmgr.fps;
  Bool suspended=Suspend(sys_winmgr_task);

  Fs->scroll_x=Fs->scroll_y=0;
  winmgr.fps=30.0;
  doc=DocOffscreenRefreshProbeNew;
  entry=doc->head.next;
  next=entry->next;
  entry->tag[1]=0;
  entry->settings.final_u32_attr=0xABCDEF00;
  next->settings.final_u32_attr=0xABCDEF00;
  cell=gr.text_base+Fs->win_top*TEXT_COLS+Fs->win_left;
  saved=*cell;
  *cell=0;
  DocOffscreenRefreshProbePartial(doc);
  if (entry->max_col==6 && next->x==6 &&
      entry->settings.final_u32_attr!=0xABCDEF00 &&
      next->settings.final_u32_attr!=0xABCDEF00)
    checks|=1;
  if ((*cell&0xFF)=='r')
    checks|=2;
  doc->updates_cnt=0;
  DocRecalc(doc,RECALCt_TO_SCRN);
  if (entry->max_col==1 && next->x==1 && doc->max_y==75)
    checks|=4;
  *cell=saved;
  DocDel(doc);

  doc=DocOffscreenRefreshProbeNew;
  entry=doc->head.next;
  next=entry->next;
  entry->y=1000;
  entry->settings.final_u32_attr=0xABCDEF00;
  next->settings.final_u32_attr=0xABCDEF00;
  DocOffscreenRefreshProbePartial(doc);
  if (entry->settings.final_u32_attr!=0xABCDEF00 && entry->y==1000 &&
      next->settings.final_u32_attr==0xABCDEF00)
    checks|=8;
  DocDel(doc);

  winmgr.fps=fps;
  Fs->scroll_x=sx;
  Fs->scroll_y=sy;
  Suspend(sys_winmgr_task,suspended);
  "Doc offscreen refresh %X DONE\n",checks;
}
DocOffscreenRefreshProbe;
