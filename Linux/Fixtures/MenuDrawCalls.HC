// Draw order and callers in Terry A. Davis's Adam/Menu.HC and Adam/Win.HC.
CTask *mc_owner;
I64 mc_n,mc_sel[72],mc_arg[72],mc_pc[72][7];
CMenuEntry *mc_first,*mc_last;

U0 McLog(U8 *)
{
  I64 i,j;
  if (Fs==mc_owner && mc_n<72) {
    j=mc_n++;
    mc_sel[j]=0;
    if (sys_cur_submenu_entry) mc_sel[j]=3;
    if (sys_cur_submenu_entry==mc_first) mc_sel[j]=1;
    if (sys_cur_submenu_entry==mc_last) mc_sel[j]=2;
    mc_arg[j]=mc_last->arg2;
    for (i=0;i<7;i++) mc_pc[j][i]=Caller(i+1);
  }
}

U8 *mc_buf;
I64 mc_calls;

U0 McInterrupt(U8 *p)
{
  if (Fs==mc_owner && ++mc_calls==2) {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    mc_buf=p;
    throw('MenuDrw',TRUE);
  }
}

U0 McDraw(CDC *,I64,I64)
{
  McLog(NULL);
}

U0 McGrab(CDC *,I64,I64,Bool)
{
  McLog(NULL);
}

Bool McAt(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=mc_n || !mc_pc[j][i]) return FALSE;
  h=FunSegFind(mc_pc[j][i],&off);
  if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
  return !StrCmp(h->str,name);
}

U0 McTest()
{
  CDC *dc=DCNew(640,480);
  CMenu *menu=MenuPush("File { First(MSG_CMD,9); Last(,'x'); } Edit { More(MSG_CMD,7); }");
  CTask *saved;
  CMenuEntry *prev;
  CProgress bars[4];
  CMsStateGlbls current;
  CGridGlbls grid;
  I64 j,sp=GetRSP,checks=0,want;
  CExcept *top=Fs->last_except;
  U8 *draw=gr.fp_draw_ms,*grab=gr.fp_draw_grab_ms;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  Bool visible=winmgr.show_menu,drag=winmgr.grab_scroll,installed=ms_hard.installed;
  mc_first=menu->sub->sub;
  mc_last=mc_first->next;
  mc_last->checked=TRUE;
  PUSHFD
  CLI
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    POPFD
    MenuPop;
    DCDel(dc);
    "Menu draw 0 DONE\n";
    return;
  }
  saved=sys_focus_task;
  prev=sys_cur_submenu_entry;
  sys_focus_task=Fs;
  MemCpy(&current,&ms,sizeof(ms));
  MemCpy(&grid,&ms_grid,sizeof(grid));
  MemCpy(bars,sys_progresses,sizeof(bars));
  MemSet(sys_progresses,0,sizeof(bars));
  winmgr.show_menu=ms_hard.installed=ms.show=TRUE;
  winmgr.grab_scroll=ms_grid.show=ms_grid.coord=FALSE;
  gr.fp_draw_ms=&McDraw;
  gr.fp_draw_grab_ms=&McGrab;
  ms.pos.x=0; ms.pos.y=8;
  DrawMenu(dc);
  if (sys_cur_submenu_entry==mc_first) checks|=1;
  ms.pos.y=16;
  mc_n=0;
  mc_owner=Fs;
  ext[EXT_HEAPLOG_MALLOC]=ext[EXT_HEAPLOG_FREE]=&McLog;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  WinFinalUpdate(dc);
  if (sys_cur_submenu_entry==mc_last && mc_last->arg2==Char2ScanCode('x')) checks|=2;
  ms.pos.y=24;
  DrawMenu(dc);
  if (!sys_cur_submenu_entry) checks|=4;
  ms.pos.y=8;
  winmgr.grab_scroll=ms_grid.coord=TRUE;
  progress1=3; progress1_max=7; progress1_tf=1.25;
  progress2=1; progress2_max=9;
  StrCpy(progress2_desc,"Ready");
  WinFinalUpdate(dc);
  if (sys_cur_submenu_entry==mc_first) checks|=8;
  winmgr.show_menu=FALSE;
  WinFinalUpdate(dc);
  if (!sys_cur_submenu_entry) checks|=16;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  ms.pos.y=8;
  mc_buf=NULL;
  mc_calls=0;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&McInterrupt;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    DrawMenu(dc);
  } catch {
    if (Fs->except_ch=='MenuDrw' && sys_cur_submenu_entry==mc_first && mc_buf)
      checks|=2048;
    Fs->catch_except=TRUE;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  Free(mc_buf);
  ms.pos.y=16;
  DrawMenu(dc);
  if (sys_cur_submenu_entry==mc_last) checks|=4096;
  mc_owner=NULL;
  gr.fp_draw_ms=draw;
  gr.fp_draw_grab_ms=grab;
  winmgr.show_menu=visible;
  winmgr.grab_scroll=drag;
  ms_hard.installed=installed;
  MemCpy(&ms,&current,sizeof(ms));
  MemCpy(&ms_grid,&grid,sizeof(grid));
  MemCpy(sys_progresses,bars,sizeof(bars));
  sys_focus_task=saved;
  sys_cur_submenu_entry=prev;
  POPFD
  if (GetRSP==sp && top==Fs->last_except) checks|=32;
  MenuPop;
  DCDel(dc);
  // The old selection stays visible until the key name is ready.
  // A miss clears it only after the last heading has been drawn.
  for (j=0;j<mc_n;j++) {
    if (j<7 || 41<=j<64) want=1;
    else if (7<=j<23) want=2;
    else want=0;
    if (mc_sel[j]!=want) break;
    if (j<4) {
      if (mc_arg[j]) break;
    } else if (mc_arg[j]!=Char2ScanCode('x')) break;
  }
  if (j==65 && mc_n==65) checks|=64;
  if (McAt(4,2,"Char2KeyName") && McAt(4,3,"ScanCode2KeyName") &&
      McAt(4,4,"DrawMenu") && McAt(4,5,"WinFinalUpdate") &&
      McAt(4,6,"McTest")) checks|=128;
  if (McAt(7,1,"StrPrintJoin") && McAt(7,2,"GrPrint") &&
      McAt(7,3,"DrawMenu") && McAt(7,4,"WinFinalUpdate") &&
      McAt(11,0,"Free") && McAt(11,1,"DrawMenu") && McAt(15,4,"McTest"))
    checks|=256;
  if (McAt(14,0,"McDraw") && McAt(14,1,"DrawMs") && McAt(14,2,"WinFinalUpdate") &&
      McAt(47,0,"McGrab") && McAt(47,1,"DrawMs") && McAt(64,2,"WinFinalUpdate"))
    checks|=512;
  if (McAt(23,2,"GrPrint") && McAt(23,3,"WinFinalUpdate") &&
      McAt(25,2,"MStrPrint") && McAt(25,3,"DrawProgressBars") &&
      McAt(25,4,"WinFinalUpdate") && McAt(32,2,"GrPrint") &&
      McAt(32,3,"DrawProgressBars") && McAt(35,1,"StrNew") &&
      McAt(35,2,"DrawProgressBars")) checks|=1024;
  "Menu draw %X DONE\n",checks;
}
McTest;
