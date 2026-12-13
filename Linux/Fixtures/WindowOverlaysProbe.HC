// Separate probe for Terry A. Davis's Adam/Win.HC.
I64 ov[28],ov_code[6],ov_count,ov_x,ov_y,ov_closed,ov_color;
U8 *overlay_pixels;

U0 OverlayDraw(CDC *dc,I64 x,I64 y)
{
  ov_count++;
  ov_x=x; ov_y=y;
  ov_color=dc->color;
  GrRect(dc,x,y,7,5);
}

U0 OverlayGrab(CDC *dc,I64 x,I64 y,Bool closed)
{
  ov_closed=closed;
  OverlayDraw(dc,x,y);
}

U0 OverlayMouse(CDC *dc)
{
  I64 level=sys_run_level,i=2*TEXT_COLS+4,cell=gr.text_base[i];
  ov_count=0;
  gr.fp_draw_ms=&OverlayDraw;
  gr.fp_draw_grab_ms=&OverlayGrab;
  winmgr.grab_scroll=FALSE;
  ms_hard.installed=TRUE;
  ms.pos.x=175; ms.pos.y=137;
  ms.show=TRUE;
  ms.lb=ms.rb=FALSE;
  dc->color=0xC421001D;
  DrawMs(dc);
  ov[0]=ov_color;
  ov[1]=ov_count==1 && ov_x==175 && ov_y==137;
  ms.rb=TRUE;
  dc->color=0xFFFF0A0B;
  DrawMs(dc);
  ov[2]=ov_color;
  ms.lb=TRUE;
  dc->color=0xA5A50A0B;
  DrawMs(dc);
  ov[3]=ov_color;
  winmgr.grab_scroll=winmgr.grab_scroll_closed=TRUE;
  DrawMs(dc);
  ov[4]=ov_count==4 && ov_closed;
  gr.fp_draw_grab_ms=NULL;
  ov_closed=FALSE;
  DrawMs(dc);
  ov[5]=ov_count==5 && !ov_closed;
  gr.fp_draw_ms=NULL;
  dc->color=0x43210042;
  DrawMs(dc);
  ov[6]=ov_count==5 && dc->color==0x43210042;
  gr.fp_draw_ms=&OverlayDraw;
  winmgr.grab_scroll=FALSE;
  ms.show=FALSE;
  DrawMs(dc);
  ms.show=TRUE; ms_hard.installed=FALSE;
  DrawMs(dc);
  ov[7]=ov_count==5 && dc->color==0x43210042;
  ms_hard.installed=TRUE;
  ms.pos_text.x=4; ms.pos_text.y=2;
  sys_run_level=level&~(1<<RLf_VGA);
  gr.text_base[i]=0xAA553341;
  DrawMs(dc);
  ov[8]=gr.text_base[i];
  DrawMs(dc);
  ov[9]=gr.text_base[i];
  gr.text_base[i]=cell;
  sys_run_level=level;
}

U0 OverlayInput()
{
  MsInit;
  ms_hard.installed=TRUE;
  ms_hard.has_wheel=ms_hard.evt=TRUE;
  ms_hard.bttns[0]=TRUE; ms_hard.bttns[1]=FALSE;
  ms_hard.pos.x=127; ms_hard.pos.y=65; ms_hard.pos.z=-3;
  ms_hard.timestamp=987654;
  ms_hard.speed=1.0;
  WinMsUpdate;
  ov[10]=ms.has_wheel && !ms_hard.evt && ms.lb && !ms.rb;
  ov[11]=ms.pos.x==127 && ms.pos.y==65 && ms.pos.z==-3 &&
         ms.pos_text.x==15 && ms.pos_text.y==8;
  ov[12]=ms.timestamp==987654 && ms.speed==1.0;
  ms_hard.has_wheel=FALSE;
  ms_hard.pos.x=571;
  WinMsUpdate;
  ov[13]=ms.speed(I64);
  ov[14]=!ms.has_wheel && ms.pos.x==127 && ms.timestamp==987654;
  ms_hard.installed=FALSE;
  ms_hard.evt=ms_hard.has_wheel=TRUE;
  WinMsUpdate;
  ov[15]=ms.speed(I64);
  ov[16]=!ms.has_wheel && ms_hard.evt && ms.pos.x==127;
}

U0 OverlayRasters(CDC *dc)
{
  I64 level=sys_run_level,n=640*480;
  MemSet(sys_progresses,0,4*sizeof(CProgress));
  progress1=1; progress1_max=1;
  progress2=3; progress2_max=7;
  progress3=99; progress3_max=23;
  StrCpy(progress3_desc,"Complete");
  progress4=0; progress4_max=20;
  progress4_tf=2.5;
  DCFill(dc,WHITE);
  dc->thick=1;
  DrawProgressBars(dc);
  MemCpy(overlay_pixels,dc->body,n);
  ov[17]=dc->color;
  DCFill(dc,WHITE);
  dc->thick=6;
  ms_grid.x=37.5; ms_grid.y=21.25;
  ms_grid.x_offset=-3.5; ms_grid.y_offset=5.75;
  DrawWinGrid(dc);
  MemCpy(overlay_pixels+n,dc->body,n);
  ov[18]=dc->color==BLACK && dc->thick==1;
  DCFill(dc,WHITE);
  ms_grid.show=ms_grid.coord=TRUE;
  winmgr.show_menu=FALSE;
  ms_hard.installed=ms.show=TRUE;
  ov_count=0;
  WinFinalUpdate(dc);
  MemCpy(overlay_pixels+2*n,dc->body,n);
  ov[19]=ov_count==1 && ov_x==127 && ov_y==65;
  ov[20]=dc->color;
  DCFill(dc,WHITE);
  ms_grid.show=ms_grid.coord=ms.show=FALSE;
  sys_run_level=level&~(1<<RLf_VGA);
  WinFinalUpdate(dc);
  sys_run_level=level;
  MemCpy(overlay_pixels+3*n,dc->body,n);
  ov[21]=!MemCmp(overlay_pixels,dc->body,n);
}

U0 OverlayIdles()
{
  CWinMgrTimingGlbls timing,*save=winmgr.t;
  F64 factor=cpu_structs[0].idle_factor;
  MemCpy(&timing,save,sizeof(timing));
  winmgr.t=&timing;
  timing.last_calc_idle_time=tS-1.0;
  timing.last_total_jiffies=cpu_structs[0].total_jiffies-100;
  timing.last_idle_pt_hits[0]=cpu_structs[0].idle_pt_hits;
  WinCalcIdles;
  ov[24]=cpu_structs[0].idle_factor(I64);
  timing.last_calc_idle_time=tS-1.0;
  timing.last_total_jiffies=cpu_structs[0].total_jiffies-100;
  timing.last_idle_pt_hits[0]=cpu_structs[0].idle_pt_hits-100;
  WinCalcIdles;
  ov[25]=cpu_structs[0].idle_factor(I64);
  cpu_structs[0].idle_factor=factor;
  winmgr.t=save;
  ov[26]=0.25(I64);
  ov[27]=0.95(I64);
}

Bool OverlayOnTop()
{
  CTask *next=Fs->next_task;
  I64 flags=Fs->display_flags;
  Bool moved;
  TaskQueRem(Fs);
  TaskQueIns(Fs,sys_winmgr_task->next_task);
  Bts(&Fs->display_flags,DISPLAYf_WIN_ON_TOP);
  moved=WinOnTopWindows>0 && sys_winmgr_task->last_task==Fs;
  Fs->display_flags=flags;
  TaskQueRem(Fs);
  TaskQueIns(Fs,next);
  return moved;
}

U0 OverlayRun()
{
  CDC *dc=DCNew(640,480);
  I64 scan=kbd.scan_code,zoom=gr.scrn_zoom;
  Bool grab=winmgr.grab_scroll,closed=winmgr.grab_scroll_closed,menu=winmgr.show_menu;
  U8 *draw=gr.fp_draw_ms,*grab_draw=gr.fp_draw_grab_ms;
  CMsStateGlbls current,last;
  CMsHardStateGlbls hard;
  CGridGlbls grid;
  CProgress bars[4];
  overlay_pixels=MAlloc(4*640*480);
  ov_code[0]=&DrawProgressBars; ov_code[1]=&DrawWinGrid;
  ov_code[2]=&DrawMs; ov_code[3]=&WinFinalUpdate;
  ov_code[4]=&WinMsUpdate; ov_code[5]=&WinOnTopWindows;
  ov[22]=gr.fp_final_scrn_update==&WinFinalUpdate;
  PUSHFD
  CLI
  MemCpy(&current,&ms,sizeof(ms));
  MemCpy(&last,&ms_last,sizeof(ms_last));
  MemCpy(&hard,&ms_hard,sizeof(hard));
  MemCpy(&grid,&ms_grid,sizeof(grid));
  MemCpy(bars,sys_progresses,sizeof(bars));
  gr.scrn_zoom=1;
  OverlayMouse(dc);
  OverlayInput;
  OverlayRasters(dc);
  MemCpy(&ms,&current,sizeof(ms));
  MemCpy(&ms_last,&last,sizeof(ms_last));
  MemCpy(&ms_hard,&hard,sizeof(hard));
  MemCpy(&ms_grid,&grid,sizeof(grid));
  MemCpy(sys_progresses,bars,sizeof(bars));
  gr.scrn_zoom=zoom;
  gr.fp_draw_ms=draw; gr.fp_draw_grab_ms=grab_draw;
  winmgr.grab_scroll=grab; winmgr.grab_scroll_closed=closed;
  winmgr.show_menu=menu;
  kbd.scan_code=scan;
  ov[23]=OverlayOnTop;
  OverlayIdles;
  POPFD
  DCDel(dc);
  "OVERLAYRESULT %X %X %X\n",ov,ov_code,overlay_pixels;
}
