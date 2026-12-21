// Terry A. Davis's Adam/Win.HC calls WinToTop even when WinRefocus returns NULL.
U0 WinFocusProbe()
{
  CTask *p,*tasks[128],*focus;
  I64 saved[128],i,n=0,checks=0,width;

  PUSHFD
  CLI
  focus=sys_focus_task;
  p=sys_winmgr_task;
  do {
    tasks[n]=p;
    saved[n++]=p->win_inhibit;
    p->win_inhibit|=WIF_SELF_FOCUS;
    p=p->last_task;
  } while (p!=sys_winmgr_task && n<128);
  if (p==sys_winmgr_task) {
    sys_focus_task=NULL;
    width=Fs->win_width;
    Fs->win_width=-1;
    if (!WinFocus(Fs) && !sys_focus_task)
      checks|=1;
    if (Fs->win_width==Fs->win_right-Fs->win_left+1)
      checks|=2;
    Fs->win_width=width;
    Fs->win_inhibit&=~WIF_SELF_FOCUS;
    if (!WinRefocus(Fs) && !sys_focus_task)
      checks|=4;
    if (WinRefocus==Fs && sys_focus_task==Fs)
      checks|=8;
    if (WinFocus==Fs && sys_focus_task==Fs)
      checks|=16;
  }
  for (i=0;i<n;i++)
    tasks[i]->win_inhibit=saved[i];
  sys_focus_task=focus;
  POPFD
  "Window focus %X DONE\n",checks;
}

WinFocusProbe;
