I64 swap_counts[2],swap_stage;
CTask *swap_task;
CDocEntry *swap_entry;

U0 SwapProbeWindow(I64)
{
  CDoc *action=DocNew,*plain=DocNew;
  I64 ch;
  F64 delay=ms.dbl_time;
  ms.dbl_time=1.25;
  DocPrint(action,"$$MA,\"[ACTION]\",LM=\"l\",RM=\"r\"$$\n");
  DocPrint(plain,"Plain replacement\n");
  DocTop(action);
  DocTop(plain);
  Fs->put_doc=Fs->display_doc=action;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=0;
  WinHorz(3,32);
  WinVert(6,23);
  WinToTop;
  DocRecalc(action);
  action->cur_entry=action->head.next;
  action->cur_entry->de_flags|=DOCEF_HAS_BORDER;
  swap_entry=action->cur_entry;
  swap_task=Fs;
  while (TRUE) {
    GetMsg(&ch,,1<<MSG_KEY_DOWN);
    if (ch==' ')
      swap_counts[0]++;
    if (ch=='\n')
      swap_counts[1]++;
    if (ch=='q') {
      ms.dbl_time=delay;
      return;
    }
    if (ch=='l'||ch=='r'||ch=='d') {
      swap_stage=1;
      if (ch=='r') {
        while (!ms.rb) Sleep(5);
        while (ms.rb) Sleep(5);
      } else {
        while (!ms.lb) Sleep(5);
        while (ms.lb) Sleep(5);
      }
      Sleep(150);
      Fs->put_doc=Fs->display_doc=plain;
      if (ch=='d')
        DocDel(action);
      if ((ch=='r' && ms.right_dbl_time) || (ch!='r' && ms.left_dbl_time))
        swap_stage=2;
      else
        swap_stage=3;
    }
    if (ch=='b') {
      Fs->put_doc=Fs->display_doc=action;
      swap_stage=0;
    }
  }
}

U0 SwapProbeAddresses()
{
  MemSet(swap_counts,0,sizeof(swap_counts));
  swap_task=NULL;
  swap_entry=NULL;
  swap_stage=0;
  "\n  PMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;
  "  PSW %X %X %X\n",swap_counts,&swap_stage,&swap_task;
  "  PDE %X %X %X\n",&swap_entry,&ms.left_dbl_time,&ms.right_dbl_time;
}

U0 SwapProbeStart()
{
  Spawn(&SwapProbeWindow,0,"SwapProbe",0,Fs);
}
