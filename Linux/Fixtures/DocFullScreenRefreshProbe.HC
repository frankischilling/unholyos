CDoc *DocFullScreenRows(I64 rows)
{
  CDoc *doc=DocNew;
  I64 row;
  doc->flags|=DOCF_NO_CURSOR;
  for (row=0;row<rows;row++)
    DocPrint(doc,"row %04d\n",row);
  return doc;
}

I64 DocFullScreenCount(CDoc *doc)
{
  I64 count=0;
  CDocEntry *entry=doc->head.next;
  while (entry!=doc) {
    count++;
    entry=entry->next;
  }
  return count;
}

U0 DocFullScreenRefreshProbe()
{
  CDoc *doc;
  CDocEntry *entry,*next;
  CWinScroll saved_h,saved_v;
  U32 *cell,saved;
  I64 checks=0,i;
  I64 sx=Fs->scroll_x,sy=Fs->scroll_y;
  Bool suspended=Suspend(sys_winmgr_task);

  MemCpy(&saved_h,&Fs->horz_scroll,sizeof(CWinScroll));
  MemCpy(&saved_v,&Fs->vert_scroll,sizeof(CWinScroll));
  Fs->scroll_x=Fs->scroll_y=0;

  doc=DocFullScreenRows(75);
  DocRecalc(doc);
  doc->top_line_num=40;
  entry=doc->head.next;
  next=entry->next;
  entry->tag[1]=0;
  entry->y=1000;
  entry->page_line_num=123;
  cell=gr.text_base+Fs->win_top*TEXT_COLS+Fs->win_left;
  saved=*cell;
  *cell=0;
  doc->updates_cnt=0;
  DocRecalc(doc,RECALCt_TO_SCRN);
  if (entry->max_col==1 && !entry->y && !entry->page_line_num &&
      next->x==1 && doc->min_y==0 && doc->max_y==75 && (*cell&0xFF)=='r')
    checks|=1;
  *cell=saved;

  Fs->vert_scroll.pos=10;
  Fs->vert_scroll.flags|=1<<WSSf_SET_TO_POS;
  doc->updates_cnt=0;
  DocRecalc(doc,RECALCt_TO_SCRN|RECALCF_HAS_CURSOR);
  if (doc->top_line_num==10 && doc->cur_entry->y==10+Fs->win_height/2 &&
      !(Fs->vert_scroll.flags&(1<<WSSf_SET_TO_POS)))
    checks|=2;
  DocDel(doc);

  doc=DocFullScreenRows(520);
  doc->max_entries=16;
  DocRecalc(doc);
  if (DocFullScreenCount(doc)==1040) {
    doc->max_entries=14;
    DocRecalc(doc);
    if (DocFullScreenCount(doc)==14 &&
        !StrCmp(doc->head.next->tag,"row 0513"))
      checks|=4;
  }
  DocDel(doc);

  doc=DocFullScreenRows(528);
  doc->top_line_num=520;
  doc->max_entries=16;
  entry=doc->head.next;
  for (i=0;i<1021;i++)
    entry=entry->next;
  entry->de_flags|=DOCEF_HOLD;
  doc->flags|=DOCF_DO_FULL_REFRESH;
  DocRecalc(doc,RECALCt_TO_SCRN);
  if (DocFullScreenCount(doc)==17 && doc->head.next==entry &&
      entry->type_u8==DOCT_NEW_LINE && !StrCmp(entry->next->tag,"row 0520"))
    checks|=8;
  DocDel(doc);

  Fs->scroll_x=sx;
  Fs->scroll_y=sy;
  MemCpy(&Fs->horz_scroll,&saved_h,sizeof(CWinScroll));
  MemCpy(&Fs->vert_scroll,&saved_v,sizeof(CWinScroll));
  Suspend(sys_winmgr_task,suspended);
  "Doc full screen %X DONE\n",checks;
}
DocFullScreenRefreshProbe;
