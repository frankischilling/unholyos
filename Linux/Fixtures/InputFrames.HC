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

// Keyboard.HC calls the Ctrl+Alt handler before storing the new scan code.
I64 wi_sc[5],wi_prev[5],wi_seen;

U0 WiChord(I64 sc)
{
  I64 i,j=wi_seen++;
  if (j>=5) return;
  for (i=0;i<4+(j==4);i++) wi_pc[j][i]=Caller(i+1);
  wi_sc[j]=sc;
  wi_prev[j]=kbd.scan_code;
  if (j==2) throw('WiChord',TRUE);
}

I64 WiScan()
{
  CKbdStateGlbls old;
  CFifoU8 *keys=FifoU8New(8),*mouse=FifoU8New(8),*saved;
  CFifoI64 *scan=FifoI64New(8);
  U8 *desc,*shift,last=0;
  U0 (*handler)(I64),(*build)(U8,Bool,U8 *,I64 *);
  I64 irq,bits=0,base=SCF_CTRL|SCF_ALT,prev,j,sp=GetRSP;
  Bool busy,debug;
  CTask *focus;
  I64 sc,ch;

  build=&KbdBuildSC;
  PUSHFD
  CLI
  MemCpy(&old,&kbd,sizeof(kbd));
  saved=ms_hard.fifo2;
  busy=ms_hard.install_in_progress;
  ms_hard.fifo2=mouse;
  ms_hard.install_in_progress=FALSE;
  kbd.fifo2=keys;
  kbd.scan_code_fifo=scan;
  kbd.rst=FALSE;
  handler=keydev.fp_ctrl_alt_cbs[0];
  desc=keydev.ctrl_alt_no_shift_descs[0];
  shift=keydev.ctrl_alt_shift_descs[0];
  irq=keydev.ctrl_alt_in_irq_flags;
  keydev.fp_ctrl_alt_cbs[0]=&WiChord;
  keydev.ctrl_alt_no_shift_descs[0]=keydev.ctrl_alt_shift_descs[0]="test";
  Btr(&keydev.ctrl_alt_in_irq_flags,0);
  kbd.cnt=wi_seen=0;
  kbd.scan_code=base|SC_ALT;
  FifoU8Ins(keys,0x1E);
  KbdMsHndlr(FALSE,FALSE);
  if (wi_seen==1 && wi_prev[0]==(base|SC_ALT) && wi_sc[0]==kbd.scan_code &&
      wi_sc[0]==kbd.last_down_scan_code && wi_sc[0].u8[0]==0x1E)
    bits|=1;

  Bts(&keydev.ctrl_alt_in_irq_flags,0);
  FifoU8Ins(keys,0x1E);
  KbdMsHndlr(FALSE,FALSE);
  if (wi_seen==1 && !FifoU8Cnt(keys)) bits|=2;
  kbd.scan_code=base|SCF_SHIFT|SC_SHIFT;
  FifoU8Ins(keys,0x1E);
  KbdMsHndlr(FALSE,FALSE);
  if (wi_seen==2 && wi_sc[1]&SCF_SHIFT && wi_sc[1]==kbd.scan_code &&
      wi_prev[1]==(base|SCF_SHIFT|SC_SHIFT)) bits|=4;
  Btr(&keydev.ctrl_alt_in_irq_flags,0);
  kbd.scan_code=prev=base|SC_CTRL;
  FifoU8Ins(keys,0x1E);
  try {
    KbdMsHndlr(FALSE,FALSE);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='WiChord' && wi_seen==3 && kbd.scan_code==prev &&
        wi_prev[2]==prev && kbd.last_down_scan_code==wi_sc[2]) bits|=8;
  }
  if (!kbd.cnt && !FifoI64Cnt(scan) && !FifoU8Cnt(keys) && !(GetRFlags&0x200))
    bits|=16;
  sc=base;
  Bts(&keydev.ctrl_alt_in_irq_flags,0);
  (*build)(0x1E,TRUE,&last,&sc);
  if (wi_seen==4 && wi_sc[3]==sc && wi_prev[3]==prev && last==0x1E &&
      sc==kbd.last_down_scan_code && !Bt(&sc,SCf_NEW_KEY))
    bits|=512;
  // Let GetKey poll the private queues in debugger mode. The ordinary
  // scan code releases the wait even if the callback did not run.
  focus=sys_focus_task;
  sys_focus_task=Fs;
  debug=DbgMode(TRUE);
  Btr(&keydev.ctrl_alt_in_irq_flags,0);
  kbd.scan_code=base|SC_CTRL;
  FifoU8Ins(keys,0x1E);
  FifoI64Ins(scan,0x1E);
  ch=GetKey(&sc);
  DbgMode(debug);
  sys_focus_task=focus;
  if (ch=='a' && sc==0x1E && wi_seen==5 && !FifoI64Cnt(scan) &&
      !FifoU8Cnt(keys) && !(GetRFlags&0x200)) bits|=2048;
  Bts(kbd.down_bitmap,0x1E);
  Bts(kbd.down_bitmap2,0x1E);
  FifoU8Ins(keys,0x9E);
  KbdMsHndlr(FALSE,FALSE);
  if (wi_seen==5 && kbd.cnt==1 && FifoI64Rem(scan,&sc) &&
      sc&SCF_KEY_UP && sc.u8[0]==0x1E && !Bt(kbd.down_bitmap,0x1E) &&
      !Bt(kbd.down_bitmap2,0x1E) && !(GetRFlags&0x200)) bits|=8192;
  keydev.fp_ctrl_alt_cbs[0]=handler;
  keydev.ctrl_alt_no_shift_descs[0]=desc;
  keydev.ctrl_alt_shift_descs[0]=shift;
  keydev.ctrl_alt_in_irq_flags=irq;
  MemCpy(&kbd,&old,sizeof(kbd));
  ms_hard.fifo2=saved;
  ms_hard.install_in_progress=busy;
  POPFD
  FifoU8Del(keys);
  FifoU8Del(mouse);
  FifoI64Del(scan);
  for (j=0;j<wi_seen && j<3;j++)
    if (WiAt(j,0,"KbdBuildSC") && WiAt(j,1,"KbdHndlr") &&
        WiAt(j,2,"KbdMsHndlr") && WiAt(j,3,"WiScan"))
      bits|=32<<j;
  if (GetRSP==sp) bits|=256;
  if (wi_seen>=4 && WiAt(3,0,"KbdBuildSC") && WiAt(3,1,"WiScan"))
    bits|=1024;
  if (wi_seen==5 && WiAt(4,0,"KbdBuildSC") && WiAt(4,1,"KbdHndlr") &&
      WiAt(4,2,"KbdMsHndlr") && WiAt(4,3,"GetKey") && WiAt(4,4,"WiScan"))
    bits|=4096;
  return bits;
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
  "Input frames %X %X DONE\n",checks,WiScan;
}
WiTest;
