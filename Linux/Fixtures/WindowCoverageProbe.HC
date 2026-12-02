U0 WindowCoverageProbe()
{
  CDC *dc=DCNew(16,16);
  CTask *task=CAlloc(sizeof(CTask)),*p,*saved_task=dc->win_task;
  CTask *tasks[64];
  U32 display[64];
  U16 *z=CAlloc(TEXT_ROWS*TEXT_COLS*sizeof(U16)),*old_z=gr.win_z_buf;
  U16 *map=MAlloc(8192),*old_map=gr.win_uncovered_bitmap;
  I64 highest,old_highest,i,n=0,errors=0;
  Bool pending;
  dc->win_task=task;
  dc->flags|=DCF_SCRN_BITMAP;
  dc->flags&=~DCF_ON_TOP;
  task->pix_right=task->pix_bottom=15;
  task->win_z_num=1;
  dc->color=GREEN;
  PUSHFD
  CLI
  old_highest=gr.highest_uncovered;
  gr.win_z_buf=z;
  gr.win_uncovered_bitmap=map;
  z[0]=2;
  // Top windows bypass the depth check even before the map is rebuilt.
  for (highest=0;highest<=1;highest++) {
    gr.highest_uncovered=highest;
    task->next_task=sys_winmgr_task;
    dc->body[0]=RED;
    if (GrPeek(dc,0,0)!=RED) errors++;
    GrPlot(dc,0,0);
    if (dc->body[0]!=GREEN) errors++;
    task->next_task=task;
    dc->body[0]=RED;
    if (GrPeek(dc,0,0)!=-1) errors++;
    GrPlot(dc,0,0);
    if (dc->body[0]!=RED) errors++;
  }

  // Hide these windows for one update so the uncovered cells stay observable.
  p=sys_winmgr_task;
  do {
    tasks[n]=p;
    display[n++]=p->display_flags;
    Btr(&p->display_flags,DISPLAYf_SHOW);
    p=p->next_task;
  } while (p!=sys_winmgr_task && n<64);
  if (p!=sys_winmgr_task) errors++;
  pending=Bt(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  MemSet(map,0xFF,8192);
  MemSetU16(z,5,TEXT_COLS*TEXT_ROWS);
  gr.highest_uncovered=-8;
  WinZBufUpdate;
  if (map(U8 *)[0]!=0xFF) errors++;
  gr.highest_uncovered=-1;
  WinZBufUpdate;
  if (map(U8 *)[0]!=0x20 || map(U8 *)[1]!=0xFF) errors++;
  gr.highest_uncovered=15;
  WinZBufUpdate;
  if (gr.highest_uncovered || z[0]!=5 || z[TEXT_ROWS*TEXT_COLS-1]!=5 ||
      map(U8 *)[0]!=0x20 || map(U8 *)[1] || map(U8 *)[2] ||
      map(U8 *)[3]!=0xFF) errors++;
  MemSet(map,0,8192);
  MemSetU16(z,0xFFFF,TEXT_ROWS*TEXT_COLS);
  MemSetU16(z,0,8);
  for (i=8;i<16;i+=4) {
    z[i]=3; z[i+1]=16; z[i+2]=17; z[i+3]=33;
  }
  z[TEXT_ROWS*TEXT_COLS-1]=0xFFFE;
  WinZBufUpdate;
  if (map[0]!=9 || map[1]!=3 || map[2]!=2 || map[4095]!=0xC000)
    errors++;
  for (i=3;i<4095;i++)
    if (map[i]) errors++;
  for (i=0;i<n;i++) tasks[i]->display_flags=display[i];
  if (pending) Bts(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  gr.highest_uncovered=old_highest;
  gr.win_uncovered_bitmap=old_map;
  gr.win_z_buf=old_z;
  POPFD
  dc->win_task=saved_task;
  DCDel(dc);
  Free(task);
  Free(map);
  Free(z);
  "Window coverage errors %d\n",errors;
}
WindowCoverageProbe;
