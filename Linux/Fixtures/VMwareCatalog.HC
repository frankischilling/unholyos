// The host appends the per-program input sequence and the original include
// to this Once.HC on a private DVD. Leave both frames in the observer's heap.
U0 VMNote(U8 *text)
{
  U8 *p=text;
  OutU8(0x3FB,3);
  while (*p) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*p++);
  }
  Free(text);
}

U0 VMFail(U8 *msg)
{
  VMNote(MStrPrint("\nVM FAILED %s\n",msg));
  while (TRUE) Sleep(1000);
}

I64 VMLabel(U8 *label)
{
  I64 i,j,n=StrLen(label);
  U32 *cells;
  F64 until=tS+18;
  do {
    cells=gr.text_base;
    for (i=0;i<=TEXT_ROWS*TEXT_COLS-n;i++)
      if (cells[i].u8[0]==*label) {
        for (j=1;j<n && cells[i+j].u8[0]==label[j];j++);
        if (j==n) return i;
      }
    Sleep(20);
  } while (tS<until);
  VMFail(label);
  return 0;
}

U0 VMClick(U8 *label)
{
  I64 cell=VMLabel(label),x=(cell%TEXT_COLS)*FONT_WIDTH+3,
      y=(cell/TEXT_COLS)*FONT_HEIGHT+3;
  MsSet(x,y,0,FALSE,FALSE);
  Sleep(120);
  MsSet(x,y,0,TRUE,FALSE);
  Sleep(120);
  MsSet(x,y,0,FALSE,FALSE);
  Sleep(250);
}

U0 VMKey(I64 ch,I64 sc=0)
{
  CTask *target=sys_focus_task;
  if (!sc) sc=Char2ScanCode(ch);
  if (!target || !sc) VMFail("keyboard");
  TaskMsg(target,NULL,MSG_KEY_DOWN,ch,sc,0);
  Sleep(65);
  if (TaskValidate(target))
    TaskMsg(target,NULL,MSG_KEY_UP,ch,sc|SCF_KEY_UP,0);
  Sleep(235);
}

U0 VMDraw(CTask *owner)
{
  F64 until=tS+20;
  I64 updates;
  while (owner->popup_task || !owner->draw_it) {
    if (tS>=until) VMFail("draw callback");
    Sleep(10);
  }
  updates=winmgr.updates;
  while (winmgr.updates-updates<2) {
    if (tS>=until) VMFail("first frame");
    Sleep(10);
  }
}

I64 *vm_watch=NULL,*vm_motion=NULL,vm_before=0;
Bool vm_returned=FALSE;

I64 vm_slider=0;
U0 VMPosition(I64 *state,I64 left,I64 right)
{
  F64 until=tS+5;
  while (state[0]!=left || state[1]!=right) {
    if (tS>until)
      VMFail(MStrPrint("slider at %d,%d expected %d,%d mouse %d,%d,%d",
            state[0],state[1],left,right,ms.pos.x,ms.pos.y,ms.lb));
    Sleep(10);
  }
}

U0 VMSlider()
{
  CTask *task;
  CCtrl *c;
  I64 x,y,*state;
  F64 until=tS+10;
  do {
    if (tS>until) VMFail("slider startup");
    Sleep(20);
    c=sys_winmgr_task->last_ctrl;
  } while (!c || c==vm_before || c->scrn_right<=c->scrn_left);
  x=c->scrn_left;
  y=c->scrn_top;
  state=c->state;
  if (!state || !(224<x<=564) || !(9<=y<=409) ||
        c->scrn_right-x!=62 || c->scrn_bottom-y!=70)
    VMFail("slider bounds");
  MsSet(x+20,y+31,0,FALSE,FALSE);
  Sleep(100);
  MsSet(x+20,y+31,0,TRUE,FALSE);
  Sleep(120);
  MsSet(x+20,y+31,0,FALSE,FALSE);
  VMPosition(state,0,0);
  // Expose Adam's desktop and repeat the same click. Drag beyond the
  // slider before releasing to exercise capture and position clamping.
  task=sys_winmgr_task->next_task;
  while (task!=sys_winmgr_task) {
    if (task!=Fs) LBtr(&task->display_flags,DISPLAYf_SHOW);
    task=task->next_task;
  }
  WinZBufUpdate;
  WinHorz(1,26);
  Sleep(250);
  MsSet(x+20,y+31,0,TRUE,FALSE);
  VMPosition(state,18,0);
  Sleep(120);
  MsSet(x+20,y-5,0,TRUE,FALSE);
  VMPosition(state,29,0);
  MsSet(x+20,y-5,0,FALSE,FALSE);
  Sleep(120);
  MsSet(x+41,y+25,0,FALSE,FALSE);
  Sleep(120);
  MsSet(x+41,y+25,0,TRUE,FALSE);
  VMPosition(state,29,24);
  MsSet(x+41,y+25,0,FALSE,FALSE);
  Sleep(120);
  MsSet(x+75,y-5,0,FALSE,FALSE);
  vm_slider=y*GR_WIDTH+x;
  vm_motion=&vm_slider;
}

U0 VMFrame(CTask *owner,I64 index)
{
  I64 i,tick,count,state=0,installed=0,motion=0;
  U8 *frame=MAlloc(GR_WIDTH*GR_HEIGHT+TEXT_ROWS*TEXT_COLS+COLORS_NUM*8),
     *chars=frame+GR_WIDTH*GR_HEIGHT;
  U32 *cells;
  if (!gr.dc2 || gr.dc2->width_internal!=GR_WIDTH || gr.dc2->height!=GR_HEIGHT)
    VMFail("screen size");
  while (Bt(&sys_semas[SEMA_REFRESH_IN_PROGRESS],0)) Yield;
  tick=ToI64(tS*1000000);
  count=winmgr.updates;
  if (owner->popup_task || sys_focus_task!=owner) state=1;
  else if (vm_watch) {
    installed=*vm_watch;
    if (!installed || installed==vm_before) VMFail("desktop hook");
    if (vm_motion) motion=*vm_motion;
    state=2;
  } else if (owner->draw_it) state=3;
  else if (owner->next_settings) state=4;
  else if (vm_returned) state=5;
  MemCpy(frame,gr.dc2->body,GR_WIDTH*GR_HEIGHT);
  cells=gr.text_base;
  for (i=0;i<TEXT_ROWS*TEXT_COLS;i++)
    chars[i]=cells[i].u8[0];
  GrPaletteGet(chars+TEXT_ROWS*TEXT_COLS);
  VMNote(MStrPrint("\nVM FRAME %d %X %X %X %X %X %X\n",index,frame,tick,
        count,state,installed,motion));
}

// Once runs while Adam starts AutoComplete. Let ACTask install its end
// callback before closing it or ac.task can still name the next Spawn.
F64 vm_ac_until=tS+30;
while (!TaskValidate(ac.task) || !ac.task->task_end_cb) {
  if (tS>vm_ac_until) VMFail("AutoComplete startup");
  Sleep(10);
}
AutoComplete(0);
if (ac.task) VMFail("AutoComplete shutdown");
WinToTop(Fs);
WinMax;
Sleep(120);
Seed(12345);
DocClear(,1);
if (Fs->draw_it || Fs->next_settings) VMFail("terminal state");
VMNote(MStrPrint("\nVM OWNER %X\n",Fs));
