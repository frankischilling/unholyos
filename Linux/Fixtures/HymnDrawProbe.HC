// Replay two of Terry A. Davis's Sup1Hymns drawing callbacks on a
// full-size canvas. Start each song through the JukeBox preview task.
U8 *hy_pixels;
I64 hy_frames,hy_note;
F64 hy_beats[4]={0,0.125,0.625,3.375};

U0 HymnDraw(U8 *path,I64 index)
{
  U8 *msg=MStrPrint("Seed(12345);ExeFile(\"%s\");",path);
  CTask *task,*canvas=CAlloc(sizeof(CTask));
  CDC *dc;
  F64 limit;
  CSndData *head=&scrncast.snd_head,*event;
  I64 i;
  canvas->pix_width=640;
  canvas->pix_height=480;
  hy_frames=hy_note=0;
  hy_pixels=CAlloc(4*640*480);
  MusicSettingsRst;
  ScrnCast(1,1);
  event=head->last;
  task=SingleSong(msg,"Hymn draw");
  Free(msg);
  limit=tS+20.0;
  while (TaskValidate(task) && tS<limit && !hy_note) {
    while (event->next!=head && !hy_note) {
      event=event->next;
      hy_note=event->ona;
    }
    if (!hy_note) Sleep(5);
  }
  if (TaskValidate(task)) {
    Suspend(task);
    if (task->draw_it && hy_note) {
      music.tempo=0.0;
      for (i=0;i<4;i++) {
        dc=DCNew(640,480);
        MemSet(dc->body,LTCYAN,640*480);
        music.last_Beat=hy_beats[i];
        (*task->draw_it)(canvas,dc);
        MemCpy(hy_pixels+640*480*i,dc->body,640*480);
        DCDel(dc);
        hy_frames++;
      }
    }
    MusicSettingsRst;
    Suspend(task,FALSE);
    Kill(task);
  }
  Free(canvas);
  if (scrncast.ona) hy_note=0;
  ScrnCast(0);
  "HYDRAW%d %X %X %X\n",index,hy_pixels,&hy_frames,&hy_note;
}
