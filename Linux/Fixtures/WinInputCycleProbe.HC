U0 WinInputCycleProbe()
{
  I64 result=0,inhibit=Fs->win_inhibit,scan_a=0x1E;
  I64 x=ms.pos.x,y=ms.pos.y,z=ms.pos.z,arg1,arg2;
  Bool lb=ms.lb,rb=ms.rb;
  I64 mask=1<<MSG_KEY_DOWN|1<<MSG_MS_MOVE|1<<MSG_MS_L_DOWN|1<<MSG_MS_L_UP;

  Fs->win_inhibit=WIF_SELF_MS_L|WIF_SELF_MS_R|WIF_FOCUS_TASK_MS_L_D;
  MsSet(160,160,0,FALSE,FALSE);
  Refresh(2);
  FlushMsgs;

  PUSHFD
  CLI
  MsSet(180,172,0,TRUE,FALSE);
  FifoI64Ins(kbd.scan_code_fifo,scan_a|scan_a<<32);
  if (!ScanMsg(&arg1,&arg2,mask))
    result|=1;
  MsSet(212,188,0,FALSE,FALSE);
  POPFD
  Refresh(2);
  if (ScanMsg(&arg1,&arg2,mask)==MSG_KEY_DOWN && arg1=='a')
    result|=2;
  if (ScanMsg(&arg1,&arg2,mask)==MSG_MS_MOVE &&
      arg1+Fs->pix_left+Fs->scroll_x==212 &&
      arg2+Fs->pix_top+Fs->scroll_y==188)
    result|=4;
  if (!ScanMsg(&arg1,&arg2,mask))
    result|=8;
  MsSet(212,188,7,FALSE,FALSE);
  Refresh(2);
  if (ms_last.pos.z==7 && !ScanMsg(&arg1,&arg2,mask))
    result|=16;

  MsSet(x,y,z,lb,rb);
  Refresh(2);
  FlushMsgs;
  Fs->win_inhibit=inhibit;
  "Input cycle %X DONE\n",result;
}

WinInputCycleProbe;
