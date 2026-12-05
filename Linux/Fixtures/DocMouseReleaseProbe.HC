CTask *release_tasks[2];
CDocEntry *release_entries[2];
I64 release_counts[4];

U0 ReleaseProbeWindow(I64 n)
{
  CDoc *doc=DocNew;
  I64 ch;
  DocPrint(doc,"$$MA,\"[ACTION]\",LM=\"l\",RM=\"r\"$$\nother\n");
  DocTop(doc);
  doc->win_task=Fs;
  Fs->put_doc=Fs->display_doc=doc;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=WIF_FOCUS_TASK_MS_L_D|WIF_FOCUS_TASK_MS_R_D;
  WinHorz(3+n*39,32+n*39);
  WinVert(6,23);
  WinToTop;
  DocRecalc(doc);
  doc->cur_entry=doc->head.next;
  doc->cur_col=0;
  release_entries[n]=doc->cur_entry;
  release_entries[n]->de_flags|=DOCEF_HAS_BORDER;
  release_tasks[n]=Fs;
  while (TRUE) {
    GetMsg(&ch,,1<<MSG_KEY_DOWN);
    if (ch==' ')
      release_counts[n*2]++;
    if (ch=='\n')
      release_counts[n*2+1]++;
  }
}

U0 ReleaseProbeStart()
{
  MemSet(release_tasks,0,sizeof(release_tasks));
  MemSet(release_entries,0,sizeof(release_entries));
  MemSet(release_counts,0,sizeof(release_counts));
  Spawn(&ReleaseProbeWindow,0,"ReleaseProbeA",0,Fs);
  Spawn(&ReleaseProbeWindow,1,"ReleaseProbeB",0,Fs);
}

U0 ReleaseProbeAddresses()
{
  MemSet(release_tasks,0,sizeof(release_tasks));
  MemSet(release_entries,0,sizeof(release_entries));
  MemSet(release_counts,0,sizeof(release_counts));
  "\n  MB %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;
  "  OBS %X %X %X\n",&release_counts[0],&release_tasks[0],&sys_focus_task;
  "  ENTRIES %X %X %X\n",&release_entries[0],&winmgr.updates,&ms.pos_text;
}
