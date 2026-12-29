I64 DocSourceRows(U8 *name,Bool nasm)
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*last,*first;
  I64 i,checks=0;
  U32 *cell=gr.text_base+Fs->win_top*TEXT_COLS+Fs->win_left;
  U32 old[2*TEXT_COLS];
  I64 state=DOCSS_COMMENT;

  doc->flags|=DOCF_PLAIN_TEXT|DOCF_NO_CURSOR;
  StrCpy(doc->filename.name,name);
  if (nasm)
    DocPrint(doc,"; 'open\n");
  else
    DocPrint(doc,"auto n=1'000; // 'open\n");
  for (i=1;i<63;i++)
    DocPrint(doc,"test\t%02d\n",i);
  if (nasm)
    DocPrint(doc,"DB \x60quote\\\x60\n;end\x60 MOV RAX,1\n");
  else
    DocPrint(doc,"/* quote \"\n end*/ U8 n=1;\n");
  DocPrint(doc,"// %090d\n",0);
  DocRecalc(doc);
  for (entry=doc->head.next;entry!=doc && entry->y!=63;entry=entry->next);
  first=entry;
  last=doc->head.last;
  if (first==doc || last==doc) {
    DocDel(doc);
    return 0;
  }
  if (nasm) state=DOCSS_DBL_QUOTE;
  if (first->settings.state==state &&
      first->next->settings.state==first->settings.state &&
      first->next->next->settings.state==DOCSS_NORMAL &&
      first->next->next->de_flags&DOCEF_HIGHLIGHT)
    checks|=1;
  if (first->next->next->x==0 && first->next->next->y==64 &&
      last->y==65 && last->x==93 && last->settings.state==DOCSS_NORMAL)
    checks|=2;
  MemCpy(old,cell,sizeof(old));
  doc->top_line_num=64;
  for (i=0;i<2;i++) {
    MemSet(cell,0,sizeof(old));
    doc->updates_cnt=i;
    doc->flags&=~(DOCF_DO_FULL_REFRESH|DOCF_BWD_MOVEMENT);
    DocRecalc(doc,RECALCt_TO_SCRN);
    if (nasm) {
      if ((cell[TEXT_COLS+3]&0xFFF)==((LTPURPLE<<8)+'0') &&
          (cell[1]&0xFFF)==((BROWN<<8)+'e') &&
          (cell[6]&0xFFF)==((BLUE<<8)+'M') &&
          (cell[10]&0xFFF)==((LTRED<<8)+'R'))
        checks|=4<<i;
    } else if ((cell[TEXT_COLS+3]&0xFFF)==((GREEN<<8)+'0') &&
               (cell[1]&0xFFF)==((GREEN<<8)+'e') &&
               (cell[7]&0xFFF)==((BLUE<<8)+'U') &&
               (cell[12]&0xFFF)==((LTPURPLE<<8)+'1'))
      checks|=4<<i;
  }
  MemCpy(cell,old,sizeof(old));
  DocDel(doc);
  return checks;
}

U0 DocSourceState()
{
  I64 checks,sx=Fs->scroll_x,sy=Fs->scroll_y;
  F64 fps=winmgr.fps;
  Bool suspended=Suspend(sys_winmgr_task);

  Fs->scroll_x=Fs->scroll_y=0;
  winmgr.fps=30.0;
  checks=DocSourceRows("State.UCPP.Z",FALSE);
  checks|=DocSourceRows("State.asm",TRUE)<<4;
  checks|=DocSourceRows("State.inc",TRUE)<<8;
  checks|=DocSourceRows("State.inc",FALSE)<<12;
  winmgr.fps=fps;
  Fs->scroll_x=sx;
  Fs->scroll_y=sy;
  Suspend(sys_winmgr_task,suspended);
  "Source rows %X DONE\n",checks;
}
DocSourceState;
