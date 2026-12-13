// Compare the installed mouse and window routines with Terry A. Davis's
// Kernel/SerialDev/Mouse.HC and Adam/WinMgr.HC.
extern U0 MsHardSpeedSet();
extern U0 MsHardSetPre();
extern U0 MsHardSetPost();
extern U0 MsHardHndlr();
extern U0 MsHardSet(I64 x,I64 y,I64 z,I64 l,I64 r);

I64 msp[40],msp_code[10],msp_click[16];

U0 MSPReset()
{
  I64 t=GetTSC;
  CMsStateGlbls zero;
  MemSet(&zero,0,sizeof(zero));
  MemSet(&ms,1,sizeof(ms));
  MemSet(&ms_last,1,sizeof(ms_last));
  ms_grid.snap=ms_grid.show=ms_grid.coord=TRUE;
  ms_grid.x=5; ms_grid.y_offset=31; ms_grid.z_speed=4;
  MsInit;
  msp[9]=!MemCmp(&ms_last,&zero,sizeof(zero));
  msp[10]=ms.timestamp>=t && ms.timestamp<=GetTSC;
  msp[11]=ms.dbl_time(I64);
  zero.scale.x=zero.scale.y=zero.scale.z=1.0;
  zero.timestamp=ms.timestamp;
  zero.show=TRUE;
  zero.dbl_time=ms.dbl_time;
  msp[12]=!MemCmp(&ms,&zero,sizeof(zero));
  msp[13]=!ms_grid.snap && !ms_grid.show && !ms_grid.coord &&
          ms_grid.x==8 && ms_grid.y==8 && ms_grid.z==8 &&
          !ms_grid.x_offset && !ms_grid.y_offset && !ms_grid.z_offset &&
          ms_grid.x_speed==1 && ms_grid.y_speed==1 && ms_grid.z_speed==1;
}

U0 MSPHard()
{
  ms_hard.pos.x=10; ms_hard.pos.y=20; ms_hard.pos.z=0;
  ms_hard.scale.x=0.5; ms_hard.scale.y=0.5; ms_hard.scale.z=1.0;
  ms_hard.timestamp=cnts.time_stamp_freq+123;
  ms_hard_last.timestamp=123;
  ms_hard.evt=FALSE;
  MsHardSetPre;
  msp[14]=ms_hard_last.timestamp==123 && ms_hard_last.pos.x==10 &&
          ms_hard_last.pos.y==20 && !ms_hard_last.evt;
  ms_hard.prescale.x=26; ms_hard.prescale.y=48; ms_hard.prescale.z=-4;
  MsHardSetPost;
  msp[15]=ms_hard.evt && ms_hard.pos.x==13 && ms_hard.pos.y==24 &&
          ms_hard.pos.z==-4 && ms_hard.speed==5.0;
  msp[16]=ms_hard_last.timestamp==ms_hard.timestamp;
  ms_hard.speed=12.0;
  MsHardSpeedSet;
  msp[17]=ms_hard.speed==12.0;
  MsHardSetPre;
  ms_hard.timestamp++;
  ms_hard.evt=FALSE;
  ms_hard.bttns[4]=!ms_hard.bttns[4];
  MsHardSetPost;
  msp[18]=ms_hard.evt && ms_hard.speed==12.0 &&
          ms_hard_last.timestamp==ms_hard.timestamp-1;
  ms_grid.x_speed=2.0;
  MsHardSet(680,-16,3,TRUE,FALSE);
  msp[19]=ms_hard.prescale.x==680 && ms_hard.prescale.y==-32 &&
          ms_hard.pos.z==3 && ms_hard.bttns[0] && !ms_hard.bttns[1];
  msp[20]=ms.offset.x==-41 && ms.offset.y==16;
}

U0 MSPPackets(CFifoU8 *f)
{
  I64 i;
  static U8 packet[8]={0x3F,253,251,0x3E,0x08,9,4,7};
  MsInit;
  ms_hard.fifo2=f;
  ms_hard.pkt_size=4;
  ms_hard.scale.x=ms_hard.scale.y=ms_hard.scale.z=1.0;
  MsHardSet(100,80,0,258,-1);
  msp[32]=ms_hard.bttns[0](U8);
  msp[33]=ms_hard.bttns[1](U8);
  for (i=0;i<8;i++)
    FifoU8Ins(f,packet[i]);
  MsHardHndlr;
  msp[34]=FifoU8Cnt(f)==4 && ms_hard.pos.x==97 &&
          ms_hard.pos.y==85 && ms_hard.pos.z==-2;
  msp[35]=ms_hard.bttns[0] && ms_hard.bttns[1] && ms_hard.bttns[2] &&
          ms_hard.bttns[3] && ms_hard.bttns[4];
  MsHardHndlr;
  msp[36]=!FifoU8Cnt(f) && ms_hard.pos.x==106 &&
          ms_hard.pos.y==81 && ms_hard.pos.z==5;
  msp[37]=!ms_hard.bttns[0] && !ms_hard.bttns[1] && !ms_hard.bttns[2] &&
          !ms_hard.bttns[3] && !ms_hard.bttns[4] && ms_hard_last.bttns[4];
  ms_hard.pkt_size=3;
  FifoU8Ins(f,0x0A); FifoU8Ins(f,5);
  MsHardHndlr;
  msp[38]=!FifoU8Cnt(f) && ms_hard.pos.x==111 &&
          ms_hard.pos.y==81 && ms_hard.pos.z==5 && ms_hard.bttns[1];
  ms_hard.evt=FALSE;
  MsHardHndlr;
  msp[39]=ms_hard.evt && !ms_hard.bttns[1] && ms_hard_last.bttns[1];
}

U0 MSPClicks()
{
  I64 i,x,y;
  MsInit;
  MemSet(&old_ms,0,sizeof(old_ms));
  ms.presnap.x=ms.pos.x=155;
  ms.presnap.y=ms.pos.y=117;
  winmgr.grab_scroll=TRUE;
  msp[21]=!WinQueIPMsgs(FALSE) && !old_ms.presnap.x && !ms_last.pos.x;
  winmgr.grab_scroll=FALSE;
  msp_click[0]=WinQueIPMsgs(FALSE);
  msp_click[1]=WinQueIPMsgs(FALSE);
  msp[22]=!MemCmp(&ms,&old_ms,sizeof(ms)) && !MemCmp(&ms,&ms_last,sizeof(ms));
  Fs->win_inhibit=WIF_SELF_MS_L|WIF_SELF_MS_R|
                  WIF_FOCUS_TASK_MS_L_D|WIF_FOCUS_TASK_MS_R_D;
  ms.lb=TRUE;
  msp_click[2]=WinQueIPMsgs(FALSE);
  ms.lb=FALSE;
  msp_click[3]=WinQueIPMsgs(FALSE);
  ms.rb=TRUE;
  msp_click[4]=WinQueIPMsgs(FALSE);
  ms.rb=FALSE;
  msp_click[5]=WinQueIPMsgs(FALSE);
  msp[23]=!ScanMsg(,,0x1FF0);
  Fs->win_inhibit=WIF_SELF_MS_L|WIF_SELF_MS_R;
  ms.dbl_time=8.0;
  for (i=0;i<2;i++) {
    ms.lb=!i; ms.rb=!!i;
    msp_click[6+i*5]=WinQueIPMsgs(FALSE);
    ms.lb=ms.rb=FALSE;
    msp_click[7+i*5]=WinQueIPMsgs(FALSE);
    ms.lb=!i; ms.rb=!!i;
    msp_click[8+i*5]=WinQueIPMsgs(FALSE);
    if (i) ms.right_dbl_time=tS-1.0;
    else ms.left_dbl_time=tS-1.0;
    msp_click[9+i*5]=WinQueIPMsgs(FALSE);
    if (i)
      msp[25]=ms.right_dbl && ms.right_down_sent;
    else
      msp[24]=ms.left_dbl && ms.left_down_sent && !ms.right_dbl;
    ms.lb=ms.rb=FALSE;
    msp_click[10+i*5]=WinQueIPMsgs(FALSE);
  }
  msp[26]=!ms.left_dbl_time && !ms.right_dbl_time && !ScanMsg(,,0x1FF0);
  ms.lb=TRUE;
  WinQueIPMsgs(TRUE);
  ms.pos.x=209; ms.pos.y=63; ms.lb=FALSE;
  ms.left_dbl_time=tS-1.0;
  msp[27]=WinQueIPMsgs(TRUE)==MSG_MS_L_UP;
  msp[28]=ScanMsg(&x,&y,0x1FF0)==MSG_MS_L_DOWN &&
          x+Fs->pix_left+Fs->scroll_x==155 && y+Fs->pix_top+Fs->scroll_y==117;
  msp[29]=ScanMsg(&x,&y,0x1FF0)==MSG_MS_L_UP &&
          x+Fs->pix_left+Fs->scroll_x==209 && y+Fs->pix_top+Fs->scroll_y==63;
}

U0 MSPIdle()
{
  CWinMgrTimingGlbls timing,*save=winmgr.t;
  F64 factor=cpu_structs[0].idle_factor;
  MemCpy(&timing,save,sizeof(timing));
  winmgr.t=&timing;
  timing.last_calc_idle_time=tS-1.0;
  timing.last_total_jiffies=cpu_structs[0].total_jiffies-100;
  timing.last_idle_pt_hits[0]=cpu_structs[0].idle_pt_hits-25;
  WinCalcIdles;
  msp[30]=cpu_structs[0].idle_factor(I64);
  WinCalcIdles;
  msp[31]=timing.calc_idle_cnt==save->calc_idle_cnt+1 &&
          timing.calc_idle_delta_time<0.25;
  cpu_structs[0].idle_factor=factor;
  winmgr.t=save;
}

U0 MSPRun()
{
  CMsStateGlbls current,last,old;
  CMsHardStateGlbls hard,previous;
  CGridGlbls grid;
  CFifoU8 *f=FifoU8New(16);
  I64 inhibit=Fs->win_inhibit;
  Bool grab=winmgr.grab_scroll;
  msp_code[0]=&MsInit; msp_code[1]=&MsHardSpeedSet;
  msp_code[2]=&MsHardSetPre; msp_code[3]=&MsHardSetPost;
  msp_code[4]=&MsHardSet; msp_code[5]=&WinQueIPMsgs;
  msp_code[6]=&WinCalcIdles; msp_code[7]=&old_ms; msp_code[8]=&ms_hard_last;
  msp_code[9]=&MsHardHndlr;
  msp[0]=sizeof(CMsStateGlbls);
  msp[1]=offset(CMsStateGlbls.timestamp);
  msp[2]=offset(CMsStateGlbls.dbl_time);
  msp[3]=offset(CMsStateGlbls.left_dbl_time);
  msp[4]=offset(CMsStateGlbls.right_dbl_time);
  msp[5]=offset(CMsStateGlbls.left_dbl);
  msp[6]=offset(CMsStateGlbls.left_down_sent);
  msp[7]=offset(CMsStateGlbls.right_dbl);
  msp[8]=offset(CMsStateGlbls.right_down_sent);
  FlushMsgs;
  PUSHFD
  CLI
  MemCpy(&current,&ms,sizeof(ms));
  MemCpy(&last,&ms_last,sizeof(ms));
  MemCpy(&old,&old_ms,sizeof(ms));
  MemCpy(&hard,&ms_hard,sizeof(hard));
  MemCpy(&previous,&ms_hard_last,sizeof(hard));
  MemCpy(&grid,&ms_grid,sizeof(grid));
  MSPReset;
  MSPHard;
  MSPPackets(f);
  MSPClicks;
  MSPIdle;
  MemCpy(&ms,&current,sizeof(ms));
  MemCpy(&ms_last,&last,sizeof(ms));
  MemCpy(&old_ms,&old,sizeof(ms));
  MemCpy(&ms_hard,&hard,sizeof(hard));
  MemCpy(&ms_hard_last,&previous,sizeof(hard));
  MemCpy(&ms_grid,&grid,sizeof(grid));
  Fs->win_inhibit=inhibit;
  winmgr.grab_scroll=grab;
  POPFD
  FifoU8Del(f);
  "MSPRESULT %X %X %X\n",msp,msp_code,msp_click;
}
