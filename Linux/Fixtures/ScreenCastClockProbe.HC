I64 scc_frame_min;
U0 (*scc_old_draw)(CDC *dc);

U0 SCCDraw(CDC *dc)
{
  MemSet(dc->body,BLUE,dc->width_internal*dc->height);
  if (scrncast.record && !scrncast.dc) {
    Busy(20000);
    scc_frame_min=scrncast.t0_now+ToI64(CDATE_FREQ*(tS-scrncast.t0_tS));
  }
}

U0 ScreenCastClockProbe()
{
  I64 okay=FALSE;
  scc_old_draw=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&SCCDraw;
  DirMk("B:/SCC");
  ScrnCast(TRUE,FALSE,"B:/SCC/%X.GR");
  Refresh(3);
  if (scc_frame_min && scrncast.dc && scrncast.dc->cdt>=scc_frame_min)
    okay=TRUE;
  ScrnCast(FALSE);
  Refresh(2);
  gr.fp_final_scrn_update=scc_old_draw;
  "SC clock %d\n",okay;
}

U0 BitmapDiffTiming()
{
  CDC *base=DCNew(640,480),*update=DCCopy(base),*diff;
  I64 i,okay=TRUE,unchanged,changed;
  F64 start=tS;
  for (i=0;i<300;i++) {
    if (diff=DCDiff(base,update)) {
      okay=FALSE;
      DCDel(diff);
    }
  }
  unchanged=ToI64(1000000*(tS-start));
  update->body[319]=RED;
  update->body[479*640+320]=YELLOW;
  start=tS;
  for (i=0;i<100;i++) {
    diff=DCDiff(base,update);
    if (!diff || diff->x0!=319 || diff->y0 || diff->width!=2 ||
        diff->height!=480 || diff->body[0]!=RED ||
        diff->body[479*diff->width_internal+1]!=YELLOW)
      okay=FALSE;
    DCDel(diff);
  }
  changed=ToI64(1000000*(tS-start));
  DCDel(update);
  DCDel(base);

  base=DCNew(13,5);
  update=DCCopy(base);
  update->body[13]=0x80; // Padding in the first physical row.
  diff=DCDiff(base,update);
  if (!diff || diff->x0!=12 || diff->y0!=1 || diff->width!=1 || diff->height!=1)
    okay=FALSE;
  DCDel(diff);
  DCDel(update);
  DCDel(base);
  "Bitmap diff timing %d %d %d\n",okay,unchanged,changed;
}

BitmapDiffTiming;
ScreenCastClockProbe;
