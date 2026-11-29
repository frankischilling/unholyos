// Draw two repeatable frames through the window manager's final draw hook.
I64 scv_phase,scv_movie_size,scv_keyframe_size;
U8 *scv_movie,*scv_keyframe;
U0 (*scv_old_draw)(CDC *dc);

U0 SCVDraw(CDC *dc)
{
  MemSet(dc->body,BLUE,dc->width_internal*dc->height);
  if (scv_phase) {
    dc->body[31*dc->width_internal+41]=RED;
    dc->body[32*dc->width_internal+42]=YELLOW;
  }
}

I64 SCVCount()
{
  CDirEntry *files=FilesFind("B:/SCV/*.GR",FUF_JUST_FILES);
  I64 count=LinkedLstCnt(files);
  DirTreeDel(files);
  return count;
}

U0 ScreenCastVideoProbe()
{
  I64 bits=0;
  scv_old_draw=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&SCVDraw;
  DirMk("B:/SCV");
  scv_phase=0;
  if (!ScrnCast(TRUE,FALSE,"B:/SCV/%X.GR"))
    bits|=1;
  Refresh(4);
  if (SCVCount()==1 && scrncast.dc)
    bits|=2;
  scv_phase=1;
  Refresh(4);
  if (SCVCount()==2)
    bits|=4;
  if (ScrnCast(FALSE))
    bits|=8;
  Refresh(2);
  if (!scrncast.dc)
    bits|=16;
  ScrnCast(TRUE,TRUE,"B:/SCV/%X.GR");
  scv_phase=0;
  Refresh(3);
  ScrnCast(FALSE);
  gr.fp_final_scrn_update=scv_old_draw;
  if (SCVCount()==2)
    bits|=32;
  if (GR2MV(,"B:/SCV/*.GR","+d")==1 && !SCVCount())
    bits|=64;
  scv_movie=FileRead("B:/VID000.MV",&scv_movie_size);
  if (scv_movie && scv_movie_size>100 && !progress1 && !progress1_max)
    bits|=128;
  "SC video %X\n",bits;
}

U0 SCVSplit()
{
  CDC *dc=DCNew(640,480),*delta=DCNew(1,1),*full;
  I64 i,bits=0,first_size=0,decoded_size=0;
  U64 rng=12345;
  U8 *name,*first;
  if (dc && delta) {
    DirMk("B:/SPL");
    for (i=0;i<640*480;i++) {
      rng=rng*1664525+1013904223;
      dc->body[i]=rng>>24;
    }
    for (i=0;i<26;i++) {
      name=MStrPrint("B:/SPL/%02d.GR",i);
      dc->cdt=101+i;
      GRWrite(name,dc,0);
      Free(name);
    }
    delta->x0=13;
    delta->y0=17;
    delta->cdt=127;
    delta->body[0]=RED;
    GRWrite("B:/SPL/26.GR",delta,0);
    if (GR2MV("B:/PART%03d.MV","B:/SPL/*.GR","+d")==2)
      bits|=1;
    first=FileRead("B:/PART000.MV",&first_size);
    if (first && first_size==26*(32+17+640*480))
      bits|=2;
    Free(first);
    scv_keyframe=FileRead("B:/PART001.MV",&scv_keyframe_size);
    if (scv_keyframe) {
      full=DCLoad(scv_keyframe,&decoded_size);
      if (full && full->width==640 && full->height==480 &&
          full->cdt==127 && decoded_size==scv_keyframe_size &&
          full->body[17*640+13]==RED && full->body[17*640+14]==dc->body[17*640+14])
        bits|=4;
      DCDel(full);
    }
  }
  DCDel(delta);
  DCDel(dc);
  "SC split %X\n",bits;
}

U0 SCVWriteFailure()
{
  I64 bits=0;
  CDirEntry *frames;
  CDC *frame;
  scv_old_draw=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&SCVDraw;
  scv_phase=0;
  FileWrite("B:/FAIL","file",4);
  ScrnCast(TRUE,FALSE,"B:/FAIL/%X.GR");
  Refresh(3);
  if (!scrncast.dc)
    bits|=1;
  scv_phase=1;
  Del("B:/FAIL");
  DirMk("B:/FAIL");
  Refresh(3);
  ScrnCast(FALSE);
  Refresh(2);
  gr.fp_final_scrn_update=scv_old_draw;
  frames=FilesFind("B:/FAIL/*.GR",FUF_JUST_FILES);
  if (frames && !frames->next) {
    frame=GRRead(frames->full_name);
    if (frame && frame->width==640 && frame->height==480 &&
        frame->body[31*640+41]==RED)
      bits|=2;
    DCDel(frame);
    if (!GR2MV("T:/SCV%03d.MV","B:/FAIL/*.GR","+d") &&
        FileFind(frames->full_name) && !progress1 && !progress1_max)
      bits|=4;
  }
  DirTreeDel(frames);
  "SC failure %X\n",bits;
}

ScreenCastVideoProbe;
