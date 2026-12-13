// Exercises Terry A. Davis's Adam/Win.HC and Adam/WinMgr.HC.
extern U0 MsHardSet(I64 x,I64 y,I64 z,I64 l,I64 r);

asm {
_WIN_PUMP_RSP::
  LEA RAX,8[RSP]
  RET
}
_extern _WIN_PUMP_RSP U64 WinPumpRSP();

I64 wp[48],wp_code[7],wp_msg[10];
I64 wp_seen,wp_drawn,wp_down,wp_up;
U0 (*wp_final)(CDC *dc);

Bool WPEntry(U8 *name,I64 code,I64 argc)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->exe_addr==code && f->arg_cnt==argc &&
        !(f->type&HTF_PUBLIC) && f->idx && !StrCmp(f->idx,"Windows");
}

Bool WPGlobal(U8 *name,U8 *addr,Bool is_public)
{
  CHashGlblVar *g=HashFind(name,Fs->hash_table,HTT_GLBL_VAR);
  return g && g->data_addr==addr && !!(g->type&HTF_PUBLIC)==is_public;
}

U0 WPEntries()
{
  wp_code[0]=&WinMgrSleep; wp_code[1]=&WinKeyNavMenu;
  wp_code[2]=&WinMgrTask; wp_code[3]=&CtrlAltG;
  wp_code[4]=&ExtendedASCII; wp_code[5]=&CtrlAltA;
  wp_code[6]=&ext_ASCII_task;
  wp[0]=WPEntry("WinMgrSleep",wp_code[0],1);
  wp[1]=WPEntry("WinKeyNavMenu",wp_code[1],0);
  wp[2]=WPEntry("WinMgrTask",wp_code[2],1);
  wp[3]=WPEntry("CtrlAltG",wp_code[3],1);
  wp[4]=WPEntry("ExtendedASCII",wp_code[4],0);
  wp[5]=WPEntry("CtrlAltA",wp_code[5],1);
  wp[6]=WPGlobal("ext_ASCII_task",&ext_ASCII_task,FALSE);
  wp[7]=keydev.fp_ctrl_alt_cbs[0]==&CtrlAltA;
  wp[8]=keydev.fp_ctrl_alt_cbs[6]==&CtrlAltG;
  wp[9]=TaskValidate(sys_winmgr_task) && gr.dc->win_task==sys_winmgr_task;
  wp[40]=WPGlobal("old_ms",&old_ms,FALSE);
  wp[41]=WPGlobal("ms_last",&ms_last,FALSE);
  wp[42]=WPGlobal("ms_hard_last",&ms_hard_last,FALSE);
  wp[43]=WPGlobal("ms",&ms,TRUE) && WPGlobal("ms_hard",&ms_hard,TRUE);
  wp[44]=WPGlobal("winmgr",&winmgr,TRUE) && WPGlobal("ms_grid",&ms_grid,TRUE);
}

Bool WPInside(CCtrl *,I64 x,I64 y)
{
  wp_seen++;
  return x==183 && y==124;
}

U0 WPPump(CCtrl *c)
{
  I64 frame=winmgr.updates,scan=0x1E,x,y,mask=0x1FFC;
  U64 before=WinPumpRSP;
  F64 ideal=winmgr.ideal_refresh_tS;
  FlushMsgs;
  FifoI64Flush(kbd.scan_code_fifo);
  Fs->win_inhibit=WIF_SELF_MS_L|WIF_SELF_MS_R|WIG_DBL_CLICK;
  ms_hard.installed=FALSE;
  winmgr.grab_scroll=FALSE;
  ms.lb=ms.rb=ms_last.lb=ms_last.rb=FALSE;
  ms.left_dbl_time=ms.right_dbl_time=0;
  ms.pos.x=ms.presnap.x=167; ms.pos.y=ms.presnap.y=124;
  old_ms.presnap.x=98; old_ms.presnap.y=124;
  FifoI64Ins(kbd.scan_code_fifo,scan|scan<<32);
  LBts(&Fs->task_flags,TASKf_HAS_SONG);
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  winmgr.last_refresh_tS=tS-2.0;
  wp_msg[0]=WinMgrSleep(TRUE);
  wp[10]=!FifoI64Cnt(kbd.scan_code_fifo) && !ScanMsg(,,mask);
  wp[11]=old_ms.presnap.x==98 && winmgr.fps==1.0;
  wp[12]=!Bt(&Fs->task_flags,TASKf_HAS_SONG);
  wp[13]=!Bt(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  wp[14]=winmgr.updates==frame && winmgr.ideal_refresh_tS==ideal;
  winmgr.last_refresh_tS=tS+2.0;
  FifoI64Ins(kbd.scan_code_fifo,scan|scan<<32);
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  wp_msg[1]=WinMgrSleep;
  wp[15]=winmgr.fps==99.0;
  wp[16]=old_ms.presnap.x==167 && ms_last.pos.x==167;
  wp_msg[2]=ScanMsg(&x,&y,mask);
  wp[17]=x=='a' && y==(scan|scan<<32);
  wp_msg[3]=ScanMsg(&x,&y,mask);
  wp[18]=x+Fs->pix_left+Fs->scroll_x==167 && y+Fs->pix_top+Fs->scroll_y==124;
  wp[19]=!ScanMsg(,,mask);

  c->inside_ctrl=&WPInside;
  QueIns(c,Fs->last_ctrl);
  wp_seen=0;
  ms.pos.x=ms.presnap.x=183;
  ms.lb=TRUE;
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  wp_msg[4]=WinMgrSleep(FALSE);
  wp[20]=wp_seen==1 && !ScanMsg(,,mask);
  wp[21]=ms_last.lb && old_ms.lb && old_ms.presnap.x==183;
  Fs->win_inhibit|=WIF_FOCUS_TASK_CTRLS;
  ms.lb=FALSE;
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  wp_msg[5]=WinMgrSleep;
  wp_msg[6]=ScanMsg(&x,&y,mask);
  wp[22]=wp_seen==1 && x+Fs->pix_left+Fs->scroll_x==183;
  wp[23]=!ms_last.lb && !old_ms.lb && !ScanMsg(,,mask);
  QueRem(c);
  c->inside_ctrl=NULL;
  winmgr.grab_scroll=TRUE;
  ms.pos.x=ms.presnap.x=195;
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  wp_msg[7]=WinMgrSleep;
  wp[24]=old_ms.presnap.x==183 && !ScanMsg(,,mask);
  winmgr.grab_scroll=FALSE;
  ms_hard.installed=ms_hard.evt=TRUE;
  ms_hard.pos.x=213; ms_hard.pos.y=125;
  ms_hard.bttns[0]=ms_hard.bttns[1]=FALSE;
  LBts(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  wp_msg[8]=WinMgrSleep;
  wp[25]=old_ms.presnap.x==195 && !ms_hard.evt;
  wp[26]=ms.pos.x==213 && ms.pos.y==125;
  wp_msg[9]=ScanMsg(&x,&y,mask);
  wp[27]=x+Fs->pix_left+Fs->scroll_x==195;
  wp[28]=!WinKeyNavMenu && winmgr.updates==frame;
  wp[29]=WinPumpRSP==before;
}

U0 WPFinal(CDC *dc)
{
  if (wp_final)
    (*wp_final)(dc);
  if (old_ms.lb!=ms.lb && Bt(&sys_semas[SEMA_REFRESH_IN_PROGRESS],0))
    wp_drawn=winmgr.updates;
}

U0 WPClick(CCtrl *,I64 x,I64 y,Bool down)
{
  I64 i=30+down*3;
  if (down) wp_down++; else wp_up++;
  wp[i]=wp_drawn+1==winmgr.updates;
  wp[i+1]=!Bt(&sys_semas[SEMA_REFRESH_IN_PROGRESS],0) && Fs==sys_winmgr_task;
  wp[i+2]=x==96 && y==80 && ms.lb==down && old_ms.lb!=down;
}

U0 WPLive(CCtrl *c)
{
  I64 x=Fs->pix_left+96,y=Fs->pix_top+80;
  Fs->win_inhibit=WIG_DBL_CLICK;
  c->left=80; c->right=112;
  c->top=64; c->bottom=96;
  c->left_click=&WPClick;
  wp_drawn=-1;
  wp_up=wp_down=0;
  MsSet(x,y,0,FALSE,FALSE);
  QueIns(c,Fs->last_ctrl);
  Refresh(3);
  wp_final=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&WPFinal;
  MsHardSet(x,y,0,TRUE,FALSE);
  Refresh(3);
  wp[36]=wp_down==1 && !wp_up && old_ms.lb;
  MsHardSet(x,y,0,FALSE,FALSE);
  Refresh(3);
  wp[37]=wp_down==1 && wp_up==1 && !old_ms.lb;
  gr.fp_final_scrn_update=wp_final;
  QueRem(c);
}

U0 WPRefresh()
{
  Bool suspended=Suspend(sys_winmgr_task);
  I64 n=winmgr.updates,x,y;
  F64 last=winmgr.last_refresh_tS;
  FlushMsgs;
  old_ms.presnap.x=ms.presnap.x-1;
  wp[45]=WinMgrSleep==MSG_MS_MOVE;
  wp[46]=winmgr.updates==n+1 && winmgr.last_refresh_tS>last &&
         !Bt(&sys_semas[SEMA_REFRESH_IN_PROGRESS],0);
  wp[47]=ScanMsg(&x,&y,1<<MSG_MS_MOVE)==MSG_MS_MOVE &&
         x+Fs->pix_left+Fs->scroll_x==ms_last.pos.x &&
         y+Fs->pix_top+Fs->scroll_y==ms_last.pos.y;
  Suspend(sys_winmgr_task,suspended);
}

U0 WinPumpRun()
{
  CCtrl *c=CAlloc(sizeof(CCtrl));
  CMsStateGlbls current,last,old;
  CMsHardStateGlbls hard;
  CWinMgrGlbls wm;
  CTask *target=ext_ASCII_task;
  I64 inhibit=Fs->win_inhibit;
  U64 before;
  MemSet(wp,0,sizeof(wp));
  c->type=CTRLT_GENERIC;
  c->win_task=Fs;
  c->flags=CTRLF_SHOW;
  WPEntries;
  Refresh(2);
  PUSHFD
  CLI
  MemCpy(&current,&ms,sizeof(ms));
  MemCpy(&last,&ms_last,sizeof(ms));
  MemCpy(&old,&old_ms,sizeof(ms));
  MemCpy(&hard,&ms_hard,sizeof(hard));
  MemCpy(&wm,&winmgr,sizeof(wm));
  WPPump(c);
  MemCpy(&ms,&current,sizeof(ms));
  MemCpy(&ms_last,&last,sizeof(ms_last));
  MemCpy(&old_ms,&old,sizeof(old_ms));
  MemCpy(&ms_hard,&hard,sizeof(ms_hard));
  MemCpy(&winmgr,&wm,sizeof(wm));
  POPFD
  WPLive(c);
  WPRefresh;
  Fs->win_inhibit=inhibit;
  Free(c);
  MsSet(current.pos.x,current.pos.y,current.pos.z,current.lb,current.rb);
  Refresh(2);
  ext_ASCII_task=Fs;
  before=WinPumpRSP;
  ExtendedASCII;
  wp[38]=WinPumpRSP==before;
  wp[39]=ext_ASCII_task==Fs;
  ext_ASCII_task=target;
  FlushMsgs;
  "WINPUMP %X %X %X\n",wp,wp_code,wp_msg;
}
