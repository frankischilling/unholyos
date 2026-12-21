// Direct calls into Terry A. Davis's InFile, TaskSettings and WallPaper helpers.
U0 DesktopHooks()
{
  I64 checks=0,x=ms.pos.x,y=ms.pos.y,z=ms.pos.z;
  I64 l=in_plot_l,r=in_plot_r;
  CTask *t=Fs;
  CTaskSettings *saved;
  CWallPaperGlbls *old_wall=wall;
  CCtrl *c,*tail;
  if (sizeof(CWallPaperGlbls)==1184 && offset(CWallPaperGlbls.last_swap_cnter)==8 &&
      offset(CWallPaperGlbls.last_calc_idle_delta_time)==1032 &&
      offset(CWallPaperGlbls.top_line)==1040 && sizeof(CWallPaperGlbls.top_line)==STR_LEN)
    checks|=1;
  if (sizeof(CTaskWallPaperData)==sizeof(CTask.wallpaper_data) &&
      offset(CTaskWallPaperData.caller_stk)==16 && sizeof(CTaskWallPaperData.caller_stk)==128)
    checks|=2;
  if (wall && wall->last_calc_idle_delta_time>0.0)
    checks|=4;

  saved=SettingsPush;
  t->scroll_x=17;
  t->scroll_y=31;
  t->scroll_z=5;
  t->text_attr=0x4E;
  t->border_attr=0x71;
  t->task_title[0]='Z';
  SettingsPop2(t,saved);
  if (t->scroll_x==saved->scroll_x && t->scroll_y==saved->scroll_y &&
      t->scroll_z==saved->scroll_z)
    checks|=8;
  if (t->text_attr==saved->text_attr && t->border_attr==saved->border_attr &&
      !StrCmp(t->task_title,saved->task_title) && t->next_settings==saved)
    checks|=16;
  SettingsPop;

  in_plot_l=in_plot_r=FALSE;
  if (InSetMsPlot(0,202,156,0) && ms.pos.x==202 && ms.pos.y==156)
    checks|=32;
  InSetMs(0,205,159,0,FALSE,FALSE);
  if (ms.pos.x==205 && ms.pos.y==159 && !in_plot_l && !in_plot_r)
    checks|=64;
  MsSet(x,y,z);
  in_plot_l=l;
  in_plot_r=r;

  tail=sys_winmgr_task->last_ctrl;
  c=TermBttnNew;
  if (c==sys_winmgr_task->last_ctrl && c->win_task==sys_winmgr_task &&
      c->flags&CTRLF_SHOW && c->type==CTRLT_GENERIC)
    checks|=128;
  if (c->draw_it==&DrawTermBttn && c->left_click==&LeftClickTermBttn &&
      c->right==sys_winmgr_task->pix_width-1 && c->bottom==sys_winmgr_task->pix_height-1)
    checks|=256;
  LeftClickTermBttn(c,0,0,FALSE);
  QueRem(c);
  Free(c);
  WallPaperInit;
  c=sys_winmgr_task->last_ctrl;
  if (wall==old_wall && c!=tail && c->draw_it==&DrawTermBttn)
    checks|=512;
  if (c!=tail) {
    QueRem(c);
    Free(c);
  }
  "Desktop hooks %X DONE\n",checks;
}

DesktopHooks;
