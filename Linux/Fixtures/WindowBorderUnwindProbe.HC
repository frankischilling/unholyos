CTask *border_unwind_task;
I64 border_unwind_abort[4];

U0 BorderUnwindHook(CCtrl *c)
{
  CTask *task=c->win_task;
  if (Fs==sys_winmgr_task && !border_unwind_abort[0] && task->win_left!=3) {
    border_unwind_abort[1]=winmgr.updates;
    border_unwind_abort[2]=task->win_left;
    border_unwind_abort[3]=task->win_top;
    border_unwind_abort[0]=1;
    // Let the window manager update this task again after the throw.
    LBtr(&task->task_flags,TASKf_TASK_LOCK);
    throw('Border',TRUE);
  }
}

U0 BorderUnwindWindow(I64)
{
  CDoc *doc=DocNew;
  CCtrl *c=CAlloc(sizeof(CCtrl));
  DocPrint(doc,"Border drag exception probe\n");
  Fs->put_doc=Fs->display_doc=doc;
  LBts(&Fs->display_flags,DISPLAYf_SHOW);
  Fs->win_inhibit=WIG_USER_TASK_DFT;
  WinBorder(ON);
  WinHorz(3,32);
  WinVert(6,23);
  c->win_task=Fs;
  c->update_derived_vals=&BorderUnwindHook;
  QueIns(c,Fs->last_ctrl);
  WinToTop;
  border_unwind_task=Fs;
  while (TRUE)
    GetMsg(,,1<<MSG_KEY_DOWN);
}

U0 BorderUnwindAddresses()
{
  border_unwind_task=NULL;
  MemSet(border_unwind_abort,0,sizeof(border_unwind_abort));
  "\n  WBU %X %X %X\n",&border_unwind_task,border_unwind_abort,&winmgr.updates;
}

U0 BorderUnwindStart()
{
  Spawn(&BorderUnwindWindow,0,"Border drag exception",0,Fs);
}
