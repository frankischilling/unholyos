// Exercise the order of events in Terry A. Davis's Adam/WinMgr.HC.
I64 wp_mouse[11],wp_mgr_inhibit,wp_focus_inhibit;
CCtrl *wp_bar,*wp_window;
U8 *wp_draw,*wp_grab;

U0 PointerRect(CDC *dc,I64 x,I64 y,I64 w,I64 h)
{
  I64 color=dc->color;
  dc->color=BLUE;
  GrRect(dc,x,y,10,10);
  dc->color=color;
  GrRect(dc,x,y,w,h);
}

U0 PointerBox(CDC *dc,I64 x,I64 y)
{
  PointerRect(dc,x,y,5,4);
}

U0 PointerGrab(CDC *dc,I64 x,I64 y,Bool closed)
{
  PointerRect(dc,x,y,3,3+closed);
}

U0 PointerBar(CCtrl *c,I64 x,I64 y,Bool down)
{
  if (Fs!=sys_winmgr_task || c!=wp_bar)
    return;
  if (down) {
    if (!wp_mouse[0]) {
      wp_mouse[1]=x;
      wp_mouse[2]=y;
      wp_mouse[3]=winmgr.show_menu;
    }
    wp_mouse[0]++;
  } else {
    wp_mouse[5]=x;
    wp_mouse[6]=y;
    wp_mouse[4]++;
  }
}

Bool PointerEdge(CCtrl *c,I64 x,I64 y)
{
  CTask *task=c->win_task;
  if (wp_mouse[9]==1) {
    wp_mouse[9]=2;
    sys_focus_task=NULL;
    return TRUE;
  }
  if (winmgr.grab_scroll)
    wp_mouse[8]++;
  if (!wp_mouse[7] && ms.lb && !old_ms.lb &&
      y>>3==task->win_top-1 && x>>3==task->win_left+12) {
    // WinMgrTask already picked this window. Change the bounds before
    // returning the press to its border handler.
    task->pix_right=task->pix_left;
    wp_mouse[7]=1;
  }
  return FALSE;
}

U0 PointerStart()
{
  CTask *mgr=sys_winmgr_task,*focus;
  I64 old_x,msg;
  wp_mgr_inhibit=mgr->win_inhibit;
  wp_focus_inhibit=Fs->win_inhibit;
  mgr->win_inhibit&=~(WIF_SELF_GRAB_SCROLL|WIF_SELF_CTRLS);
  Fs->win_inhibit=WIG_USER_TASK_DFT;
  MemSet(wp_mouse,0,sizeof(wp_mouse));
  wp_bar=CAlloc(sizeof(CCtrl));
  wp_bar->win_task=mgr;
  wp_bar->type=CTRLT_GENERIC;
  wp_bar->flags=CTRLF_SHOW|CTRLF_CAPTURE_RIGHT_MS;
  wp_bar->left=280;
  wp_bar->right=320;
  wp_bar->bottom=7;
  wp_bar->right_click=&PointerBar;
  wp_window=CAlloc(sizeof(CCtrl));
  wp_window->win_task=Fs;
  wp_window->type=CTRLT_GENERIC;
  wp_window->flags=CTRLF_SHOW;
  wp_window->inside_ctrl=&PointerEdge;
  PUSHFD
  CLI
  QueIns(wp_bar,mgr->last_ctrl);
  QueIns(wp_window,Fs->last_ctrl);
  // A hit callback can change focus before WinQueIPMsgs selects a queue.
  focus=sys_focus_task;
  old_x=old_ms.presnap.x;
  old_ms.presnap.x=ms.presnap.x-1;
  wp_mouse[9]=1;
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  msg=WinMgrSleep;
  wp_mouse[10]=!sys_focus_task && !msg && old_ms.presnap.x!=ms.presnap.x;
  old_ms.presnap.x=old_x;
  sys_focus_task=focus;
  wp_draw=gr.fp_draw_ms;
  wp_grab=gr.fp_draw_grab_ms;
  gr.fp_draw_ms=&PointerBox;
  gr.fp_draw_grab_ms=&PointerGrab;
  winmgr.grab_scroll=TRUE;
  winmgr.grab_scroll_closed=TRUE;
  POPFD
  Sleep(110);
  winmgr.grab_scroll_closed=FALSE;
  "\nPTRA %X %X %X\n",wp_mouse,&mgr->scroll_x,&winmgr.grab_scroll;
  "PTRB %X %X %X\n",&Fs->win_left,&Fs->win_top,&winmgr.show_menu;
}

U0 PointerEnd()
{
  PUSHFD
  CLI
  gr.fp_draw_ms=wp_draw;
  gr.fp_draw_grab_ms=wp_grab;
  QueRem(wp_bar);
  QueRem(wp_window);
  sys_winmgr_task->win_inhibit=wp_mgr_inhibit;
  Fs->win_inhibit=wp_focus_inhibit;
  POPFD
  Free(wp_bar);
  Free(wp_window);
  WinMax;
  "Pointer cleanup %d\n",6*7;
}
