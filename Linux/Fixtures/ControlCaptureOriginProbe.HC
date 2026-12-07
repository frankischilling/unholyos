I64 capture_stats[16],capture_abort[9];
U0 (*capture_final)(CDC *dc);

U0 CaptureResume(CDC *dc)
{
  gr.fp_final_scrn_update=capture_final;
  capture_abort[5]=winmgr.updates-capture_abort[3];
  capture_abort[4]=cnts.jiffies-capture_abort[2];
  if (capture_final)
    (*capture_final)(dc);
}

U0 CaptureThrow()
{
  if (capture_abort[0]) {
    capture_abort[0]=0;
    capture_abort[2]=cnts.jiffies;
    capture_abort[3]=winmgr.updates;
    capture_final=gr.fp_final_scrn_update;
    gr.fp_final_scrn_update=&CaptureResume;
    capture_abort[1]=1;
    throw('CtrlIn',TRUE);
  }
}
CTask *capture_task;

U0 CaptureClick(CCtrl *c,I64 x,I64 y,Bool down,I64 button)
{
  I64 *s=capture_stats+button*8;
  if (down) {
    CaptureThrow;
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

U0 CaptureWheel(CCtrl *c,I64 delta)
{
  no_warn c;
  if (capture_abort[0])
    capture_abort[7]=delta;
  CaptureThrow;
  capture_abort[8]=delta;
  capture_abort[6]++;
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
  c->wheel_chg=&CaptureWheel;
  QueIns(c,Fs->last_ctrl);
  WinHorz(3,32);
  WinVert(6,23);
  WinToTop;
  TaskDerivedValsUpdate;
  capture_task=Fs;
  do {
    GetMsg(&ch,,1<<MSG_KEY_DOWN);
    if (ch=='e') {
      MemSet(capture_abort,0,sizeof(capture_abort));
      capture_abort[4]=-1;
      capture_abort[0]=1;
    }
  } while (ch!='q');
}

U0 CaptureAddresses()
{
  MemSet(capture_stats,0,sizeof(capture_stats));
  capture_task=NULL;
  "\n  CAPMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;
  "  CAPST %X %X %X\n",capture_stats,&capture_task,&sys_focus_task;
  "  CAPEX %X %X %X\n",capture_abort,&ms.has_wheel,&winmgr.updates;
}

U0 CaptureStart()
{
  Spawn(&CaptureWindow,0,"CaptureProbe",0,Fs);
}
