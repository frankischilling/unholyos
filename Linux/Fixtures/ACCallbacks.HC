// Direct calls to Terry A. Davis's AutoComplete and button callbacks.
U0 ACProbeProgress(Bool *started)
{
  Cd("B:/");
  ACProgressTask(started);
}

U0 ACCallbacks()
{
  I64 bits=0,scroll=Fs->scroll_x,i;
  Bool show=Bt(&Fs->display_flags,DISPLAYf_SHOW),started=FALSE;
  CTask *worker;
  CDirContext *context;
  I32 colors[2];
  CCtrlBttnState state;
  CCtrl *c;
  CDC *dc=DCNew(24,24);
  U8 data[513];

  if (PROGRESS_BAR_HEIGHT==20 && PROGRESS_BAR_WIDTH==480) bits|=1;
  colors[0]=BLUE;
  colors[1]=RED;
  c=CtrlBttnNew(2,2,16,16,2,"A\0B\0",colors,&state);
  if (c->draw_it==&DrawCtrlBttn && c->left_click==&LeftClickCtrlBttn)
    bits|=2;
  LeftClickCtrlBttn(c,4,4,TRUE);
  LeftClickCtrlBttn(c,4,4,FALSE);
  if (state.state==1) bits|=4;
  DrawCtrlBttn(dc,c);
  if (GrPeek0(dc,2,2)==BLACK && GrPeek0(dc,4,4)==RED &&
      dc->color==(RED^(WHITE<<16+WHITE))) bits|=8;
  LeftClickCtrlBttn(c,4,4,TRUE);
  if (!state.state) bits|=16;
  CtrlBttnDel(c);
  DCDel(dc);

  if (ac.hash_table) {
    if (AutoCompleteSize==HashTableSize2(ac.hash_table)+MSize2(acd.word_lst))
      bits|=32;
  } else if (!AutoCompleteSize) bits|=32;
  Fs->scroll_x=1;
  ACTaskCtrl(SCF_CTRL,SCF_CTRL,Fs,Fs);
  if (!Bt(&Fs->display_flags,DISPLAYf_SHOW)) bits|=64;
  ACTaskAlt(SCF_ALT,SCF_ALT,NULL,Fs);
  if (Bt(&Fs->display_flags,DISPLAYf_SHOW)) bits|=128;
  ACTaskCtrl(SCF_CTRL,SCF_CTRL,Fs,Fs);
  Fs->scroll_x=scroll;
  ACTaskNormal(0,0,Fs,Fs);
  if (Bt(&Fs->display_flags,DISPLAYf_SHOW)) bits|=256;
  if (!show) {
    Btr(&Fs->display_flags,DISPLAYf_SHOW);
    WinZBufUpdate;
  }

  if (context=DirContextNew("B:/",,,TRUE)) {
    DirMk("Adam");
    DirMk("Adam/AutoComplete");
    ACProgressTask(&started);
    if (started && !progress1 && !progress1_max && !*progress1_desc) bits|=512;
    MemSet(data,'D',sizeof(data));
    FileWrite(ACD_DEF_FILENAME_Z,data,sizeof(data));
    started=FALSE;
    worker=Spawn(&ACProbeProgress,&started);
    for (i=0;i<200 && !started;i++) Sleep(5);
    if (started && progress1_max==2 &&
        !StrCmp(progress1_desc,"Uncompressing Dictionary")) bits|=1024;
    // RAM writes bypass ATAWBlks. Advance the counter one block at a time.
    blkdev.write_cnt++;
    for (i=0;i<200 && progress1!=1;i++) Sleep(5);
    if (progress1==1 && progress1_max==2) bits|=4096;
    blkdev.write_cnt++;
    for (i=0;i<200 && TaskValidate(worker);i++) Sleep(5);
    if (!TaskValidate(worker) && !progress1 && !progress1_max && !*progress1_desc)
      bits|=2048;
    DirContextDel(context);
  }
  "AC callbacks %X DONE\n",bits;
}
ACCallbacks;
