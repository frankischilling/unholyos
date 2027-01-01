I64 focus_results[5];
CTask *focus_windows[2];

U0 FocusProbeWindow(I64 n)
{
  CDoc *doc=DocNew;
  I64 msg,arg1,arg2;

  DocPrint(doc,"Menu focus window %d\n",n);
  DocTop(doc);
  Fs->put_doc=Fs->display_doc=doc;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=0;
  WinHorz(3+32*n,30+32*n);
  WinVert(6,15);
  if (n)
    MenuPush("LongHead { Alpha(MSG_CMD,21,201); Beta(MSG_CMD,22,202); }"
      "Next { Mid(MSG_CMD,23,203); } Then { End(MSG_CMD,24,204); }");
  else {
    MenuPush("A { One(MSG_CMD,11,101); Two(MSG_CMD,12,102); }"
      "B { End(MSG_CMD,13,103); } C { Third(MSG_CMD,14,104); }");
    WinToTop;
  }
  focus_windows[n]=Fs;
  while (TRUE) {
    msg=GetMsg(&arg1,&arg2,1<<MSG_CMD|1<<MSG_KEY_DOWN);
    if (msg==MSG_CMD) {
      focus_results[2+n]=arg2;
      focus_results[n]=arg1;
    } else if (arg1=='p') {
      MenuPop;
      focus_results[4]=1;
    } else if (arg1=='q') {
      if (n && focus_windows[0])
        TaskMsg(focus_windows[0],NULL,MSG_KEY_DOWN,'q',0,0);
      MenuPop;
      return;
    }
  }
}

U0 FocusProbeSwitch(I64 close_origin)
{
  while (!winmgr.show_menu || ms.pos.x!=32 || ms.pos.y!=8)
    Sleep(5);
  WinToTop(focus_windows[1]);
  if (close_origin)
    Refresh(2);
  if (close_origin==1)
    TaskMsg(focus_windows[0],NULL,MSG_KEY_DOWN,'p',0,0);
  else if (close_origin==2) {
    Kill(focus_windows[0],TRUE);
    while (Gs->next_dying!=&Gs->next_dying)
      Sleep(5);
    focus_windows[0]=NULL;
    focus_results[4]=1;
  }
}

U0 FocusProbeMouseSwitch(I64)
{
  while (!winmgr.show_menu || !ms.lb || ms.pos.x!=40 || ms.pos.y!=8)
    Sleep(5);
  WinToTop(focus_windows[1]);
}

U0 FocusProbeAddresses()
{
  "\n  MFA %X %X %X\n",&ms.pos.x,&winmgr.updates,&sys_focus_task;
  "  MFB %X %X %X\n",focus_windows,focus_results,&winmgr.show_menu;
  "  MFC %X %X %X\n",kbd.down_bitmap,&ms.lb,&ms.rb;
}

U0 FocusProbeStart(I64 close_origin,Bool pointer=FALSE)
{
  MemSet(focus_results,0,sizeof(focus_results));
  MemSet(focus_windows,0,sizeof(focus_windows));
  Spawn(&FocusProbeWindow,1,"MenuB",0,Fs);
  while (!focus_windows[1])
    Sleep(5);
  Spawn(&FocusProbeWindow,0,"MenuA",0,Fs);
  while (!focus_windows[0])
    Sleep(5);
  if (pointer)
    Spawn(&FocusProbeMouseSwitch,0,"MenuSwitch",0,Fs);
  else
    Spawn(&FocusProbeSwitch,close_origin,"MenuSwitch",0,Fs);
}
