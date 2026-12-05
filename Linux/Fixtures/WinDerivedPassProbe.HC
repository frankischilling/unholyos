I64 win_pass_task_calls=0,win_pass_mgr_calls=0;
CTask *win_pass_task;
U0 (*win_pass_previous)(CTask *task);

U0 WinDerivedPassHook(CTask *task)
{
  if (task==win_pass_task)
    win_pass_task_calls++;
  if (task==sys_winmgr_task)
    win_pass_mgr_calls++;
  if (win_pass_previous)
    (*win_pass_previous)(task);
}

U0 WinDerivedPassProbe()
{
  I64 old_left=Fs->win_left,old_right=Fs->win_right,checks=0;
  WinHorz(1,54);
  Refresh(2);

  PUSHFD
  CLI
  win_pass_task=Fs;
  win_pass_previous=fp_update_ctrls;
  fp_update_ctrls=&WinDerivedPassHook;
  Fs->win_left=3;
  POPFD
  Refresh(4);
  PUSHFD
  CLI
  fp_update_ctrls=win_pass_previous;
  if (win_pass_task_calls>=3)
    checks|=1;
  if (win_pass_mgr_calls>=3)
    checks|=2;
  if (Fs->pix_left==3*FONT_WIDTH && Fs->win_width==52)
    checks|=4;
  POPFD

  WinHorz(old_left,old_right);
  "Win derived pass %X DONE\n",checks;
}

WinDerivedPassProbe;
