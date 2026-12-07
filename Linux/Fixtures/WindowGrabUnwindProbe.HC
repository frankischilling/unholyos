CTask *grab_unwind_task;
I64 grab_unwind_state[4];
U0 (*grab_unwind_final)(CDC *dc);

U0 GrabUnwindDraw(CDC *dc)
{
  if (winmgr.grab_scroll_closed && ms.pos.x>=164) {
    gr.fp_final_scrn_update=grab_unwind_final;
    // The new scroll origin must survive recovery of the held gesture.
    grab_unwind_task->scroll_x+=64;
    grab_unwind_state[1]=grab_unwind_task->scroll_x;
    grab_unwind_state[2]=winmgr.updates;
    grab_unwind_state[3]=cnts.jiffies;
    grab_unwind_state[0]=1;
    throw('GrabDrg',TRUE);
  }
  if (grab_unwind_final)
    (*grab_unwind_final)(dc);
}

U0 GrabUnwindWindow(I64)
{
  CDoc *doc=DocNew;
  DocPrint(doc,"Grab scroll exception probe\n");
  Fs->put_doc=Fs->display_doc=doc;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=WIG_USER_TASK_DFT;
  WinHorz(3,36);
  WinVert(6,30);
  WinToTop;
  grab_unwind_task=Fs;
  grab_unwind_final=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&GrabUnwindDraw;
  while (TRUE)
    GetMsg(,,1<<MSG_KEY_DOWN);
}

U0 GrabUnwindAddresses()
{
  grab_unwind_task=NULL;
  MemSet(grab_unwind_state,0,sizeof(grab_unwind_state));
  "\n  GUA %X %X %X\n",&grab_unwind_task,grab_unwind_state,&winmgr.updates;
  "  GUB %X %X %X\n",&winmgr.grab_scroll,&winmgr.grab_scroll_closed,&cnts.jiffies;
}

U0 GrabUnwindStart()
{
  Spawn(&GrabUnwindWindow,0,"Grab scroll exception",0,Fs);
}
