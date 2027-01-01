// Input callbacks in Terry A. Davis's Adam/WinMgr.HC and Kernel/SerialDev/Keyboard.HC.
CTask *wi_owner;
I64 wi_n,wi_pc[16][6],wi_mode;

U0 WiLog(U8 *)
{
  I64 i,j;
  if (Fs==wi_owner && wi_n<16) {
    j=wi_n++;
    for (i=0;i<6;i++) wi_pc[j][i]=Caller(i+1);
    if (wi_mode==4 && j==5) sys_focus_task=NULL;
    // Release the left button during the press and change the click flag.
    if (wi_mode==1) {
      ms.lb=FALSE;
      ms.left_dbl=TRUE;
    }
    if (wi_mode==2) {
      ms.rb=TRUE;
      ms.right_dbl=FALSE;
    }
  }
}

Bool WiAt(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!wi_pc[j][i]) return FALSE;
  h=FunSegFind(wi_pc[j][i],&off);
  if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
  return !StrCmp(h->str,name);
}

U0 WiTest()
{
  CTask *saved;
  CFifoI64 *q=FifoI64New(8),*scan;
  I64 key,code,k1,k2,down=0x1E,up=0x1E|SCF_KEY_UP;
  CMsStateGlbls current,last,old;
  I64 inhibit=Fs->win_inhibit,checks=0,j,sp=GetRSP,x,y,result[4],event[6],a,b;
  U8 *name;
  U8 *m=ext[EXT_HEAPLOG_MALLOC];
  Bool drag=winmgr.grab_scroll;

  PUSHFD
  CLI
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    POPFD
    FifoI64Del(q);
    "Input frames 0 DONE\n";
    return;
  }
  saved=sys_focus_task;
  sys_focus_task=wi_owner=Fs;
  MemCpy(&current,&ms,sizeof(ms));
  MemCpy(&last,&ms_last,sizeof(ms));
  MemCpy(&old,&old_ms,sizeof(ms));
  MemSet(&ms,0,sizeof(ms));
  MemSet(&ms_last,0,sizeof(ms));
  MemSet(&old_ms,0,sizeof(ms));
  winmgr.grab_scroll=FALSE;
  Fs->win_inhibit=WIF_SELF_MS_L|WIF_SELF_MS_R;
  ms.pos.x=135; ms.pos.y=60;
  ms.dbl_time=1.0;
  ms.lb=TRUE;
  result[0]=WinQueIPMsgs(FALSE);
  ms.pos.x=171; ms.pos.y=117;
  ms.left_dbl_time=-1.0;
  wi_n=0;
  wi_mode=1;
  ext[EXT_HEAPLOG_MALLOC]=&WiLog;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  result[1]=WinQueIPMsgs(TRUE);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  event[0]=ScanMsg(&x,&y,0x1FF0);
  if (x+Fs->pix_left+Fs->scroll_x==135 && y+Fs->pix_top+Fs->scroll_y==60) checks|=1;
  event[1]=ScanMsg(&x,&y,0x1FF0);
  if (x+Fs->pix_left+Fs->scroll_x==171 && y+Fs->pix_top+Fs->scroll_y==117) checks|=2;
  a=wi_n;
  ms.left_dbl_time=0;
  ms.right_dbl_time=-1.0;
  ms.right_dbl=TRUE;
  ms.right_down_sent=FALSE;
  ms.rb=FALSE;
  wi_mode=2;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  result[2]=WinQueIPMsgs(TRUE);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  event[2]=ScanMsg(&x,&y,0x1FF0);
  event[3]=ScanMsg(&x,&y,0x1FF0);
  b=wi_n;
  wi_mode=3;
  ms.right_dbl=TRUE;
  ms.rb=FALSE;
  ms.presnap.x=20;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  result[3]=WinQueIPMsgs(TRUE);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  event[4]=ScanMsg(&x,&y,0x1FF0);
  event[5]=ScanMsg(&x,&y,0x1FF0);
  scan=kbd.scan_code_fifo;
  kbd.scan_code_fifo=q;
  wi_mode=4;
  FifoI64Ins(q,down);
  FifoI64Ins(q,up);
  ext[EXT_HEAPLOG_MALLOC]=&WiLog;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  code=KbdMsgsQue;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  if (!sys_focus_task) checks|=4;
  sys_focus_task=Fs;
  kbd.scan_code_fifo=scan;
  k1=ScanMsg(&key,&y,0xC);
  if (key==ScanCode2Char(down) && y==down) checks|=8;
  k2=ScanMsg(&key,&y,0xC);
  if (key==ScanCode2Char(up) && y==up) checks|=16;
  if (!FifoI64Cnt(q) && code==MSG_KEY_UP && k1==MSG_KEY_DOWN && k2==MSG_KEY_UP)
    checks|=32;
  wi_owner=NULL;
  Fs->win_inhibit=inhibit;
  sys_focus_task=saved;
  winmgr.grab_scroll=drag;
  MemCpy(&ms,&current,sizeof(ms));
  MemCpy(&ms_last,&last,sizeof(ms));
  MemCpy(&old_ms,&old,sizeof(ms));
  POPFD
  FifoI64Del(q);
  if (!result[0] && result[1]==MSG_MS_L_UP && a==2 &&
      event[0]==MSG_MS_L_DOWN && event[1]==MSG_MS_L_UP) checks|=64;
  if (result[2]==MSG_MS_R_D_DOWN && b==3 && event[2]==MSG_MS_R_D_DOWN &&
      !event[3]) checks|=128;
  if (result[3]==MSG_MS_R_D_UP && event[4]==MSG_MS_MOVE &&
      event[5]==MSG_MS_R_D_UP) checks|=256;
  for (j=0;j<wi_n;j++) {
    if (j<5) name="WinQueIPMsgs"; else name="KbdMsgsQue";
    if (!WiAt(j,0,"MAlloc") || !WiAt(j,1,"CAlloc") || !WiAt(j,2,"ACAlloc") ||
        !WiAt(j,3,"TaskMsg") || !WiAt(j,4,name) || !WiAt(j,5,"WiTest"))
      break;
  }
  if (j==7 && wi_n==7 && sp==GetRSP) checks|=512;
  "Input frames %X DONE\n",checks;
}
WiTest;
