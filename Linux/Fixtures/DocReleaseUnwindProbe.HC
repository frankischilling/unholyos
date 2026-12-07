CTask *release_unwind_task;
I64 release_unwind_state[3],release_unwind_keys[2];

U0 ReleaseUnwindHook(CCtrl *c)
{
  Bool down;
  if (Fs!=sys_winmgr_task || !release_unwind_state[0])
    return;
  if (release_unwind_state[0]==1)
    down=ms.lb;
  else
    down=ms.rb;
  if (down)
    release_unwind_state[1]=1;
  else if (release_unwind_state[1]) {
    release_unwind_state[2]=winmgr.updates;
    release_unwind_state[0]=0;
    // Allow the next derived-value pass to acquire the task lock.
    LBtr(&c->win_task->task_flags,TASKf_TASK_LOCK);
    throw('DocRel',TRUE);
  }
}

U0 ReleaseUnwindWindow(I64)
{
  CDoc *doc=DocNew;
  CCtrl *c=CAlloc(sizeof(CCtrl));
  I64 ch;
  ms.dbl_time=1.25;
  DocPrint(doc,"$$MA,\"[ACTION]\",LM=\"l\",RM=\"r\"$$\n");
  DocTop(doc);
  Fs->put_doc=Fs->display_doc=doc;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=WIG_USER_TASK_DFT;
  WinHorz(3,32);
  WinVert(6,23);
  WinToTop;
  DocRecalc(doc);
  doc->cur_entry=doc->head.next;
  doc->cur_entry->de_flags|=DOCEF_HAS_BORDER;
  c->win_task=Fs;
  c->update_derived_vals=&ReleaseUnwindHook;
  QueIns(c,Fs->last_ctrl);
  release_unwind_task=Fs;
  while (TRUE) {
    GetMsg(&ch,,1<<MSG_KEY_DOWN);
    if (ch==' ')
      release_unwind_keys[0]++;
    if (ch=='\n')
      release_unwind_keys[1]++;
    if (ch=='l'||ch=='r') {
      release_unwind_state[1]=release_unwind_state[2]=0;
      release_unwind_state[0]=1+(ch=='r');
    }
  }
}

U0 ReleaseUnwindAddresses()
{
  release_unwind_task=NULL;
  MemSet(release_unwind_state,0,sizeof(release_unwind_state));
  MemSet(release_unwind_keys,0,sizeof(release_unwind_keys));
  "\n  DRU %X %X %X\n",&release_unwind_task,release_unwind_state,release_unwind_keys;
  "  DRT %X %X %X\n",&ms.left_dbl_time,&ms.right_dbl_time,&winmgr.updates;
}

U0 ReleaseUnwindStart()
{
  Spawn(&ReleaseUnwindWindow,0,"Document release exception",0,Fs);
}
