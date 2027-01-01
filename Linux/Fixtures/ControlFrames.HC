// Control dispatch in Terry A. Davis's Kernel/KTask.HC and Adam/Ctrls/CtrlsA.HC.
U8 *ctrl_pc[9];
I64 ctrl_index,ctrl_lock;

U0 ControlTaskHook(CTask *task)
{
  ctrl_pc[0]=Caller(1);
  if (Bt(&task->task_flags,TASKf_TASK_LOCK) && !(GetRFlags&0x200))
    ctrl_lock|=1;
}

U0 ControlUpdateHook(CCtrl *c)
{
  ctrl_pc[ctrl_index]=Caller(1);
  if (ctrl_index==1) {
    ctrl_pc[2]=Caller(2);
    if (Bt(&c->win_task->task_flags,TASKf_TASK_LOCK) && !(GetRFlags&0x200))
      ctrl_lock|=2;
  }
}

Bool ControlInsideHook(CCtrl *c,I64 x,I64 y)
{
  ctrl_pc[4]=Caller(1);
  return c && x==321 && y==-5;
}

Bool ControlCaller(I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(ctrl_pc[i],&off);
  if (h && off>0 && !StrCmp(h->str,name)) return TRUE;
  "Control frame %d %p\n",i,ctrl_pc[i];
  return FALSE;
}

U0 ControlFrames()
{
  CTask *task=CAlloc(sizeof(CTask));
  CCtrl *c=CAlloc(sizeof(CCtrl));
  CViewAngles *a=CAlloc(sizeof(CViewAngles));
  U0 (*saved)(CTask *task);
  U8 *sp=GetRSP;
  I64 bits=0,flags=GetRFlags;
  task->win_right=15;
  task->win_bottom=11;
  QueInit(&task->next_ctrl);
  QueIns(c,task->last_ctrl);
  c->win_task=task;
  c->flags=CTRLF_SHOW;
  c->update_derived_vals=&ControlUpdateHook;
  c->inside_ctrl=&ControlInsideHook;
  ctrl_lock=0;
  CLI
  saved=fp_update_ctrls;
  fp_update_ctrls=&ControlTaskHook;
  TaskDerivedValsUpdate(task,FALSE);
  fp_update_ctrls=&CtrlsUpdate;
  ctrl_index=1;
  TaskDerivedValsUpdate(task,FALSE);
  fp_update_ctrls=saved;
  SetRFlags(flags);
  ctrl_index=3;
  CtrlsUpdate(task);
  if (CtrlInside(c,321,-5)) bits|=1;
  ctrl_index=5;
  c->state=&task->horz_scroll;
  LeftClickHWinScroll(c,20,0,TRUE);
  ctrl_index=6;
  c->state=&task->vert_scroll;
  LeftClickVWinScroll(c,0,15,FALSE);
  ctrl_index=7;
  WheelChangeWinScroll(c,7);
  ctrl_index=8;
  c->state=a;
  LeftClickViewAngles(c,10,20,TRUE);
  if (ctrl_lock==3 && !Bt(&task->task_flags,TASKf_TASK_LOCK) &&
      !((GetRFlags^flags)&0x200) && sp==GetRSP) bits|=2;
  if (ControlCaller(0,"TaskDerivedValsUpdate")) bits|=4;
  if (ControlCaller(1,"CtrlsUpdate")) bits|=8;
  if (ControlCaller(2,"TaskDerivedValsUpdate")) bits|=16;
  if (ControlCaller(3,"CtrlsUpdate")) bits|=32;
  if (ControlCaller(4,"CtrlInside")) bits|=64;
  if (ControlCaller(5,"LeftClickHWinScroll")) bits|=128;
  if (ControlCaller(6,"LeftClickVWinScroll")) bits|=256;
  if (ControlCaller(7,"WheelChangeWinScroll")) bits|=512;
  if (ControlCaller(8,"LeftClickViewAngles")) bits|=1024;
  QueRem(c);
  Free(a);
  Free(c);
  Free(task);
  "Control callers %X DONE\n",bits;
}

ControlFrames;

Bool ControlDivide(CCtrl *c,Bool vert,I64 size)
{
  CWinScroll *s=c->state;
  I64 noreg okay=FALSE;
  I64 *bp,off,x=23;
  CHash *h;
  U8 *name="LeftClickHWinScroll";
  if (vert) name="LeftClickVWinScroll";
  c->win_task->pix_width=c->win_task->pix_height=size;
  c->flags=CTRLF_SHOW;
  s->pos=31;
  s->flags=s->min=s->max=0;
  if (size<0) x=0x8000000000000005;
  try {
    if (vert) LeftClickVWinScroll(c,0,x,TRUE);
    else LeftClickHWinScroll(c,x,0,TRUE);
  } catch {
    Fs->catch_except=TRUE;
    bp=Fs->except_rbp;
    h=FunSegFind(Fs->except_callers[1],&off);
    if (Fs->except_ch=='DivZero' && h && off>0 && !StrCmp(h->str,name) &&
        bp && ChkPtr(bp) && Bt(&s->flags,WSSf_SET_TO_POS) &&
        s->pos==31 && c->flags==CTRLF_SHOW) {
      bp=*bp;
      if (bp && ChkPtr(bp) && bp[1]==Fs->except_callers[1]) {
        bp=*bp;
        if (bp && ChkPtr(bp) && bp[1]==Fs->except_callers[2] && bp[2]==c)
          okay=TRUE;
      }
    }
  }
  return okay;
}

U0 ControlDivides()
{
  CTask *t=CAlloc(sizeof(CTask));
  CCtrl *c=CAlloc(sizeof(CCtrl));
  I64 mask=0;
  c->win_task=t;
  c->state=&t->horz_scroll;
  if (ControlDivide(c,FALSE,0)) mask|=1;
  if (ControlDivide(c,TRUE,0)) mask|=2;
  if (ControlDivide(c,FALSE,-1)) mask|=4;
  if (ControlDivide(c,TRUE,-1)) mask|=8;
  Free(c);
  Free(t);
  "Control divide %X DONE\n",mask;
}

ControlDivides;
