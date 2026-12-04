I64 adam_draw_count=0,adam_draw_left=0,adam_draw_top=0;
Bool adam_draw_throw=FALSE;
I64 adam_win_cursor=0,adam_win_docs=0,adam_win_controls=0,adam_win_exception=0;

U0 AdamWindowDraw(CDC *,CCtrl *c)
{
  adam_draw_count++;
  adam_draw_left=c->win_task->win_left;
  adam_draw_top=c->win_task->win_top;
  if (adam_draw_throw)
    throw('CtrlTst',TRUE);
}

I64 AdamWindowCursor()
{
  CDoc *old_display=Fs->display_doc,*doc=DocNew,*result;
  CDocEntry *old_entry;
  I64 old_col,x=Fs->pix_left+24,y=Fs->pix_top+8,res=0;
  I64 old_x=Fs->scroll_x,old_y=Fs->scroll_y,old_z=Fs->scroll_z;
  U32 old_flags=Fs->display_flags;

  doc->win_task=Fs;
  DocPrint(doc,"first line\nsecond line\nthird line");
  DocTop(doc);
  Fs->display_doc=doc;
  doc->line_start_col=1;
  doc->top_line_num=1;
  Fs->scroll_x=8;
  Fs->scroll_y=8;
  Fs->scroll_z=13;
  old_entry=doc->cur_entry;
  old_col=doc->cur_col;

  result=WinCursorPosSet(Fs,x,y,FALSE);
  if (result==doc && doc->cur_entry==old_entry && doc->cur_col==old_col &&
      Fs->scroll_x==8 && Fs->scroll_y==8 && Fs->scroll_z==13) res|=1;
  result=WinCursorPosSet(NULL,x,y);
  if (result==doc && doc->cur_col==3 &&
      !StrCmp(doc->cur_entry->tag,"second line") &&
      !Fs->scroll_x && !Fs->scroll_y && !Fs->scroll_z) res|=2;

  Fs->scroll_z=13;
  old_entry=doc->cur_entry;
  old_col=doc->cur_col;
  if (!WinCursorPosSet(Fs,Fs->pix_left-1,y) && doc->cur_entry==old_entry &&
      doc->cur_col==old_col && Fs->scroll_z==13) res|=4;
  doc->flags|=DOCF_DONT_SHOW;
  if (!WinCursorPosSet(Fs,x,y) && Fs->scroll_z==13) res|=8;
  doc->flags&=~DOCF_DONT_SHOW;
  Fs->display_flags&=~(1<<DISPLAYf_SHOW);
  if (!WinCursorPosSet(Fs,x,y,FALSE) && Fs->scroll_z==13) res|=16;

  Fs->display_flags=old_flags;
  Fs->scroll_x=old_x;
  Fs->scroll_y=old_y;
  Fs->scroll_z=old_z;
  Fs->display_doc=old_display;
  DocDel(doc);
  return res;
}

I64 AdamWindowDocs()
{
  CDoc *old_display=Fs->display_doc,*old_border=Fs->border_doc;
  CDoc *doc=DocNew,*border=DocNew;
  U8 title[STR_LEN],title_src=Fs->title_src,border_src=Fs->border_src,
     border_attr=Fs->border_attr;
  I64 old_x=Fs->scroll_x,old_y=Fs->scroll_y,old_z=Fs->scroll_z,res=0;
  MemCpy(title,Fs->task_title,STR_LEN);
  doc->win_task=border->win_task=Fs;
  DocPrint(doc,"window document");
  DocPrint(border,"window border");
  StrCpy(doc->filename.name,"T:/AdamWindow.DD");
  Fs->display_doc=doc;
  Fs->border_doc=border;
  Fs->scroll_x=8;
  Fs->scroll_y=16;
  Fs->scroll_z=7;
  Fs->title_src=TTS_TASK_NAME;
  Fs->border_src=BDS_CUR_DRV;
  DocUpdateTaskDocs(Fs);
  if (!StrCmp(Fs->task_title,Fs->task_name) &&
      Fs->border_attr==DrvTextAttrGet(Drv2Let(Fs->cur_dv))) res|=1;
  if (Fs->scroll_x==8 && Fs->scroll_y==16 && Fs->scroll_z==7) res|=2;

  Fs->title_src=TTS_ED_FILENAME;
  Fs->border_src=BDS_ED_FILENAME_DRV;
  DocUpdateTaskDocs(Fs);
  if (!StrCmp(Fs->task_title,"T:/AdamWindow.DD") &&
      Fs->border_attr==DrvTextAttrGet('T')) res|=4;
  doc->flags|=DOCF_DONT_SHOW;
  StrCpy(Fs->task_title,"hidden document");
  DocUpdateTaskDocs(Fs);
  if (!StrCmp(Fs->task_title,"hidden document")) res|=8;

  Fs->scroll_x=old_x;
  Fs->scroll_y=old_y;
  Fs->scroll_z=old_z;
  Fs->title_src=title_src;
  Fs->border_src=border_src;
  Fs->border_attr=border_attr;
  MemCpy(Fs->task_title,title,STR_LEN);
  Fs->display_doc=old_display;
  Fs->border_doc=old_border;
  DocDel(border);
  DocDel(doc);
  return res;
}

U0 AdamWindowControls(CCtrl *c)
{
  I64 left=Fs->win_left,top=Fs->win_top,right=Fs->win_right,
      bottom=Fs->win_bottom;

  Btr(&Fs->display_flags,DISPLAYf_SHOW);
  Btr(&Fs->display_flags,DISPLAYf_NO_BORDER);
  c->win_task=Fs;
  c->flags=CTRLF_SHOW|CTRLF_BORDER;
  c->draw_it=&AdamWindowDraw;
  QueIns(c,Fs->last_ctrl);
  DrawCtrls(Fs);
  if (adam_draw_count==1 && adam_draw_left==left-1 &&
      adam_draw_top==top-1 && Fs->win_left==left && Fs->win_top==top &&
      Fs->win_right==right && Fs->win_bottom==bottom &&
      Fs->pix_left==left*FONT_WIDTH && Fs->pix_top==top*FONT_HEIGHT)
    adam_win_controls|=1;
  Fs->display_flags|=1<<DISPLAYf_NO_BORDER;
  DrawCtrls(Fs);
  if (adam_draw_count==1) adam_win_controls|=2;
  c->flags=0;
  DrawCtrls(Fs);
  if (adam_draw_count==1) adam_win_controls|=4;
  c->flags=CTRLF_SHOW;
  adam_draw_throw=TRUE;
  DrawCtrls(Fs);
}

U0 AdamWindowChild(U8 *)
{
  CCtrl *c=CAlloc(sizeof(CCtrl));
  if (!c) return;
  try {
    Fs->display_flags|=1<<DISPLAYf_SHOW;
    WinToTop;
    adam_win_cursor=AdamWindowCursor;
    adam_win_docs=AdamWindowDocs;
    AdamWindowControls(c);
  } catch {
    if (Fs->except_ch=='CtrlTst' && adam_draw_count==2)
      adam_win_controls|=8;
    else
      adam_win_exception=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (c->next) QueRem(c);
  Free(c);
}

U0 AdamWindowProbe()
{
  CTask *task=Spawn(&AdamWindowChild,NULL,"Adam window probe",0);
  while (TaskValidate(task)) Yield;
  WinToTop;
  "Adam windows %X %X %X DONE\n",adam_win_cursor,adam_win_docs,adam_win_controls;
  if (adam_win_exception)
    "Adam window exception %X draws %d at %d,%d\n",adam_win_exception,
        adam_draw_count,adam_draw_left,adam_draw_top;
}

AdamWindowProbe;
