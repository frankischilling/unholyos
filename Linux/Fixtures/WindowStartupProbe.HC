// Heap ownership in Terry A. Davis's Adam/Gr/GrInitB.HC and Adam/WinMgr.HC.
I64 ws[32];

U0 WSStart(U8 *user)
{
  I64 i=24;
  if (user)
    i=28;
  WinHorz(5,37);
  WinVert(4,19);
  if (user)
    UserStartUp;
  else
    SrvStartUp;
  ws[i]=Fs->win_left==5 && Fs->win_right==37 && Fs->win_width==33;
  ws[i+1]=Fs->win_top==4 && Fs->win_bottom==19 && Fs->win_height==16;
  ws[i+2]=Fs->pix_left==40 && Fs->pix_top==32 &&
        Fs->pix_width==264 && Fs->pix_height==128;
  ws[i+3]=DocPut && DocPut==DocDisplay && DocBorder &&
        Bt(&Fs->display_flags,DISPLAYf_SHOW);
}

Bool WSContext(CDC *dc,CTask *task)
{
  return dc && dc->mem_task==task && MHeapCtrl(dc)==task->data_heap &&
        MHeapCtrl(dc->body)==task->data_heap && MHeapCtrl(dc->r)==task->data_heap;
}

U0 WindowStartupRun()
{
  I64 i,j,size;
  CDC *dc[4],*alias=scrncast.dc2_alias;
  CTask *mgr=sys_winmgr_task;
  MemSet(ws,0,sizeof(ws));
  ws[0]=TaskValidate(mgr) && mgr!=adam_task && Bt(&sys_run_level,RLf_WINMGR);
  ws[1]=mgr->win_left==0 && mgr->win_right==TEXT_COLS-1 &&
        mgr->win_top==0 && mgr->win_bottom==TEXT_ROWS-1;
  ws[2]=mgr->pix_left==0 && mgr->pix_top==0 &&
        mgr->pix_width==GR_WIDTH && mgr->pix_height==GR_HEIGHT;
  ws[3]=Bt(&mgr->display_flags,DISPLAYf_SHOW) &&
        Bt(&mgr->display_flags,DISPLAYf_NO_BORDER) &&
        !(mgr->win_inhibit&WIF_SELF_CTRLS);
  ws[4]=gr.dc->win_task==mgr && WSContext(gr.dc,adam_task);
  ws[5]=WSContext(gr.dc1,adam_task) && WSContext(gr.dc2,adam_task);
  ws[6]=WSContext(gr.dc_cache,adam_task) && WSContext(gr.scrn_image,adam_task) &&
        WSContext(gr.zoomed_dc,adam_task);
  ws[7]=MHeapCtrl(gr.to_8_bits)==adam_task->data_heap &&
        MHeapCtrl(gr.to_8_colors)==adam_task->data_heap;
  ws[8]=MHeapCtrl(gr.win_z_buf)==adam_task->data_heap &&
        MHeapCtrl(gr.win_uncovered_bitmap)==adam_task->data_heap;
  ws[9]=alias && alias->alias==gr.dc2 && alias->body==gr.dc2->body &&
        alias->win_task==mgr && alias->mem_task==mgr && !!(alias->flags&DCF_ALIAS);
  ws[10]=alias && MHeapCtrl(alias)==mgr->data_heap &&
         alias->r!=gr.dc2->r && MHeapCtrl(alias->r)==mgr->data_heap;
  ws[11]=!gr.scrn_zoom_tables[0];
  for (i=1;i<=GR_SCRN_ZOOM_MAX;i++) {
    size=i*256;
    if (size+16>=1024)
      size=((size+40+511)&~511)-40;
    if (!gr.scrn_zoom_tables[i] || MHeapCtrl(gr.scrn_zoom_tables[i])!=mgr->data_heap ||
          MSize(gr.scrn_zoom_tables[i])!=size)
      ws[11]=FALSE;
  }
  for (i=12;i<24;i++)
    ws[i]=TRUE;
  for (i=0;i<GR_PEN_BRUSHES_NUM;i++) {
    dc[0]=gr.pen_brushes[i];
    dc[1]=gr.collision_pen_brushes[i];
    dc[2]=gr.even_pen_brushes[i];
    dc[3]=gr.odd_pen_brushes[i];
    for (j=0;j<4;j++) {
      if (!dc[j] || dc[j]->mem_task!=mgr || dc[j]->win_task!=mgr)
        ws[12+j]=FALSE;
      if (!dc[j] || MHeapCtrl(dc[j])!=mgr->data_heap ||
            MHeapCtrl(dc[j]->r)!=mgr->data_heap)
        ws[16+j]=FALSE;
      if (!dc[j] || dc[j]->width!=i || dc[j]->height!=i ||
            i && MHeapCtrl(dc[j]->body)!=mgr->data_heap)
        ws[20+j]=FALSE;
    }
  }
  DeathWait(Spawn(&WSStart));
  DeathWait(Spawn(&WSStart,"User"));
  "WSRESULT %X %X %X\n",ws,mgr,&winmgr.updates;
}
