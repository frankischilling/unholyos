I64 capture_stats[16];
CTask *capture_task;

U0 CaptureClick(CCtrl *c,I64 x,I64 y,Bool down,I64 button)
{
  I64 *s=capture_stats+button*8;
  if (down) {
    if (!s[0]++) {
      s[1]=x;
      s[2]=y;
      if (button)
        c->flags&=~CTRLF_BORDER;
      WinHorz(13,42,c->win_task);
      WinVert(10,27,c->win_task);
    } else {
      s[3]=x;
      s[4]=y;
    }
  } else {
    s[5]++;
    s[6]=x;
    s[7]=y;
    c->flags|=CTRLF_BORDER;
    WinHorz(3,32,c->win_task);
    WinVert(6,23,c->win_task);
  }
}

U0 CaptureLeft(CCtrl *c,I64 x,I64 y,Bool down)
{
  CaptureClick(c,x,y,down,0);
}

U0 CaptureRight(CCtrl *c,I64 x,I64 y,Bool down)
{
  CaptureClick(c,x,y,down,1);
}

U0 CaptureWindow(I64)
{
  CDoc *doc=DocNew;
  CCtrl *c=CAlloc(sizeof(CCtrl));
  I64 ch;
  DocPrint(doc,"Control capture probe\n");
  Fs->put_doc=Fs->display_doc=doc;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=WIF_FOCUS_TASK_MS_L_D|WIF_FOCUS_TASK_MS_R_D;
  c->win_task=Fs;
  c->type=CTRLT_GENERIC;
  c->flags=CTRLF_SHOW|CTRLF_CAPTURE_LEFT_MS|CTRLF_CAPTURE_RIGHT_MS;
  c->left=c->top=12;
  c->right=c->bottom=31;
  c->left_click=&CaptureLeft;
  c->right_click=&CaptureRight;
  QueIns(c,Fs->last_ctrl);
  WinHorz(3,32);
  WinVert(6,23);
  WinToTop;
  TaskDerivedValsUpdate;
  capture_task=Fs;
  do GetMsg(&ch,,1<<MSG_KEY_DOWN);
  while (ch!='q');
}

U0 CaptureAddresses()
{
  MemSet(capture_stats,0,sizeof(capture_stats));
  capture_task=NULL;
  "\n  CAPMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;
  "  CAPST %X %X %X\n",capture_stats,&capture_task,&sys_focus_task;
}

U0 CaptureStart()
{
  Spawn(&CaptureWindow,0,"CaptureProbe",0,Fs);
}
