Bool MouseOverlapMsg(I64 code,I64 x,I64 y)
{
  I64 msg_x,msg_y;
  I64 mask=1<<MSG_MS_L_DOWN|1<<MSG_MS_L_UP|
          1<<MSG_MS_R_DOWN|1<<MSG_MS_R_UP;
  return ScanMsg(&msg_x,&msg_y,mask)==code &&
         msg_x+Fs->pix_left+Fs->scroll_x==x &&
         msg_y+Fs->pix_top+Fs->scroll_y==y;
}

U0 MouseOverlapProbe()
{
  I64 checks=0,inhibit=Fs->win_inhibit;
  I64 x=ms.pos.x,y=ms.pos.y,z=ms.pos.z;
  Bool lb=ms.lb,rb=ms.rb;
  F64 dbl_time=ms.dbl_time;
  Fs->win_inhibit=WIF_SELF_MS_L|WIF_SELF_MS_R;
  ms.dbl_time=4.0;
  MsSet(164,140,0,FALSE,FALSE);
  Refresh(2);
  FlushMsgs;
  MsSet(164,140,0,FALSE,TRUE);
  Refresh(2);
  MsSet(164,140,0,FALSE,FALSE);
  Refresh(2);

  PUSHFD
  CLI
  MsSet(222,169,0,TRUE,FALSE);
  ms.right_dbl_time=tS-1.0;
  POPFD
  Refresh(2);
  if (MouseOverlapMsg(MSG_MS_R_DOWN,164,140))
    checks|=1;
  if (MouseOverlapMsg(MSG_MS_R_UP,222,169))
    checks|=2;

  PUSHFD
  CLI
  MsSet(246,178,0,FALSE,FALSE);
  ms.left_dbl_time=tS-1.0;
  POPFD
  Refresh(2);
  if (MouseOverlapMsg(MSG_MS_L_DOWN,222,169))
    checks|=4;
  if (MouseOverlapMsg(MSG_MS_L_UP,246,178))
    checks|=8;

  ms.dbl_time=dbl_time;
  MsSet(x,y,z,lb,rb);
  Refresh(2);
  FlushMsgs;
  Fs->win_inhibit=inhibit;
  "Mouse overlap %X DONE\n",checks;
}

MouseOverlapProbe;
