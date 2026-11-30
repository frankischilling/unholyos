U0 AdamTaskStartProbe()
{
  I64 res=0;
  CTask *adam=adam_task,*mgr=sys_winmgr_task;
  CDoc *doc=adam->put_doc;
  if (!StrCmp(adam->task_name,"Adam Task CPU00") &&
      !StrCmp(adam->task_title,"Adam Task CPU00") && adam->title_src==2)
    res|=1;
  if (adam->win_left==1 && adam->win_right==78 &&
      adam->win_top==2 && adam->win_bottom==10)
    res|=2;
  if (adam->win_width==78 && adam->win_height==9 &&
      adam->pix_left==8 && adam->pix_right==631 && adam->pix_width==624 &&
      adam->pix_top==16 && adam->pix_bottom==87 && adam->pix_height==72)
    res|=4;
  if (doc && doc==adam->display_doc && doc->win_task==adam &&
      adam->border_doc && adam->border_doc!=doc &&
      adam->border_doc->win_task==adam)
    res|=8;
  if (adam->win_inhibit==0x52F0FB && adam->display_flags==0x23 &&
      adam->border_src==1)
    res|=16;
  if (mgr && !StrCmp(mgr->task_name,"Window Mgr") &&
      mgr->win_left==0 && mgr->win_right==79 &&
      mgr->win_top==0 && mgr->win_bottom==59)
    res|=32;
  if ((sys_run_level&0x5E000)==0x5E000)
    res|=64;
  "Adam task startup %X\n",res;
}

AdamTaskStartProbe;
