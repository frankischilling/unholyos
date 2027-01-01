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

// Run after Adam has entered the server loop so the window manager
// can report the failed write and return to its normal refresh loop.
Bool SCVDenied()
{
  CBlkDev *bd=Let2BlkDev('B');
  I64 flags=bd->flags;
  CDC *first,*delta;
  CDirEntry *list;
  Bool ok=FALSE;
  DirMk("B:/Denied");
  scv_phase=0;
  bd->flags|=BDF_READ_ONLY;
  ScrnCast(TRUE,FALSE,"B:/Denied/%X.GR");
  Refresh(4);
  bd->flags=flags;
  first=scrncast.dc;
  scv_phase=1;
  Refresh(4);
  if (first && scrncast.dc==first) ok=TRUE;
  ScrnCast(FALSE);
  Refresh(2);
  list=FilesFind("B:/Denied/*.GR",FUF_JUST_FILES);
  if (list && !list->next) {
    delta=GRRead(list->full_name);
    if (!delta || delta->x0!=41 || delta->y0!=31 || delta->width!=2 ||
        delta->height!=2 || delta->body[0]!=RED || delta->body[delta->width_internal+1]!=YELLOW)
      ok=FALSE;
    DCDel(delta);
  } else ok=FALSE;
  DirTreeDel(list);
  return ok;
}

U0 SCVWriteFailure()
{
  I64 bits=0,size=0,next_size=0,expected='BlkDev';
  CDirEntry *frames;
  CDC *frame;
  scv_old_draw=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&SCVDraw;
  if (SCVDenied) bits|=16;
  scv_phase=0;
  FileWrite("B:/FAIL","file",4);
  ScrnCast(TRUE,FALSE,"B:/FAIL/%X.GR");
  Refresh(3);
  frame=scrncast.dc;
  if (frame && frame->flags&DCF_ALIAS && frame->alias==gr.dc2 &&
        !frame->mem_task && frame->body!=gr.dc2->body &&
        frame->body[31*640+41]==BLUE && FileFind("B:/FAIL",NULL,FUF_JUST_DIRS))
    bits|=1;
  scv_phase=1;
  Refresh(3);
  ScrnCast(FALSE);
  Refresh(2);
  gr.fp_final_scrn_update=scv_old_draw;
  frames=FilesFind("B:/FAIL/*.GR",FUF_JUST_FILES);
  if (frames && frames->next && !frames->next->next) {
    frame=GRRead(frames->full_name);
    if (frame && frame->width==640 && frame->height==480 &&
        frame->body[31*640+41]==BLUE)
      bits|=8;
    if (frame) Free(DCSave(frame,&size));
    DCDel(frame);
    frame=GRRead(frames->next->full_name);
    if (frame && frame->x0==41 && frame->y0==31 &&
        frame->width==2 && frame->height==2 && frame->body[0]==RED &&
        frame->body[frame->width_internal+1]==YELLOW)
      bits|=2;
    // The test DVD's only free extent is its final sector padding.
    if (frame) Free(DCSave(frame,&next_size));
    if (size+next_size>DrvUnused('T')) expected='Drv';
    DCDel(frame);
    try {
      GR2MV("T:/SCV%03d.MV","B:/FAIL/*.GR");
    } catch {
      if (Fs->except_ch==expected && FileFind(frames->full_name) &&
          FileFind(frames->next->full_name) && progress1==2 && progress1_max==2)
        bits|=4;
      Fs->catch_except=TRUE;
    }
    progress1=progress1_max=0;
  }
  DirTreeDel(frames);
  "SC failure %X\n",bits;
}

U0 SCVProtected()
{
  CDC *dc=DCNew(3,2);
  CSndData head;
  CBlkDev *bd=Let2BlkDev('B');
  I64 flags=bd->flags,i,bits=0,size,bytes;
  U8 *packed,*movie;
  I64 (*write)(CDrv *dv,U8 *dir,U8 *name,U8 *buf,I64 size,CDate cdt,I64 attr);
  write=&RedSeaFileWrite;
  QueInit(&head);
  head.tS=0;
  head.ona=60;
  dc->palette[BLUE]=0x123456789ABC;
  dc->cdt=1234;
  MemSet(dc->body,BLUE,dc->width_internal*dc->height);
  packed=DCSave(dc,&size);
  GRWrite("B:/SCVTest.GR",dc);
  bd->flags|=BDF_READ_ONLY;
  for (i=0;i<6;i++) {
    try {
      switch (i) {
        case 0: GRWrite("B:/SCVTest.GR",dc); break;
        case 1: GRScrnCaptureWrite("T:/SCVScrn.GR",FALSE); break;
        case 2: AUWrite("B:/SCVTest.GR",&head,NULL,0); break;
        case 3: GR2MV("B:/SCVTest.GR","B:/SCVTest.GR"); break;
        case 4: (*write)(Let2Drv('B'),"/","SCVTest.GR","x",1,Now,0); break;
        case 5: ClusAlloc(Let2Drv('T'),0,4); break;
      }
    } catch {
      if (i==1 || i==5) {
        if (Fs->except_ch=='Drv') bits|=1<<i;
      } else if (Fs->except_ch=='BlkDev') bits|=1<<i;
      Fs->catch_except=TRUE;
    }
    Cd("B:/");
  }
  bd->flags=flags;
  if (progress1==1 && progress1_max==1 && FileFind("B:/SCVTest.GR"))
    bits|=64;
  progress1=progress1_max=0;
  if (AUWrite("B:/SCVSnd",&head,NULL,0)==9 && FileFind("B:/SCVSnd.AU"))
    bits|=128;
  if (GR2MV("B:/SCVT%03d.MV","B:/SCVTest.GR","+d")==1 &&
      FileFind("B:/SCVT000.MV") && !FileFind("B:/SCVTest.GR"))
    bits|=256;
  movie=FileRead("B:/SCVT000.MV",&bytes);
  if (movie && bytes==size && !MemCmp(movie,packed,size))
    bits|=1024;
  Free(movie);
  Free(packed);
  // +d consumes a frame before the last movie write. Use a disposable copy.
  GRWrite("B:/SCVDel.GR",dc);
  try {
    GR2MV("T:/DEL%03d.MV","B:/SCVDel.GR","+d");
  } catch {
    if ((Fs->except_ch=='Drv' || Fs->except_ch=='BlkDev') &&
        !FileFind("B:/SCVDel.GR") && progress1==1 && progress1_max==1)
      bits|=512;
    Fs->catch_except=TRUE;
  }
  Cd("B:/");
  progress1=progress1_max=0;
  DCDel(dc);
  "SC protected %X DONE\n",bits;
}

ScreenCastVideoProbe;
