// Run the original DrawIt from Terry A. Davis's Sup1Hymns/awake.HC.
// Keep the static angle in this copy independent of the live preview.
I64 awake_times[6];
U8 *awake_pixels;
F64 awake_beats[6]={0,0.125,0.625,3.375,15.875,16.0};

U0 AwakeDraw(U8 *path)
{
  I64 i;
  F64 start;
  CDC *dc;
  CHashFun *fn;
  U0 (*draw)(CTask *,CDC *);
  if (!ExeFile2(path,CCF_JUST_LOAD)) return;
  fn=HashFind("DrawIt",Fs->hash_table,HTT_FUN);
  if (!fn) return;
  draw=fn->exe_addr;
  dc=DCNew(640,480);
  awake_pixels=MAlloc(6*640*480);
  MusicSettingsRst;
  music.tempo=0.0;
  for (i=0;i<6;i++) {
    DCRst(dc);
    MemSet(dc->body,LTCYAN,640*480);
    music.last_Beat=awake_beats[i];
    start=tS;
    (*draw)(Fs,dc);
    awake_times[i]=ToI64((tS-start)*1000000);
    MemCpy(awake_pixels+i*640*480,dc->body,640*480);
  }
  MusicSettingsRst;
  DCDel(dc);
  "AWAKEDATA %X %X %X\n",awake_pixels,awake_times,draw;
}
