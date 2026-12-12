// Replay Terry A. Davis's Sup1Hymns/worship.HC and Sup2Hymns/deemed.HC
// at fixed beats. Use the original embedded sprites and DrawIt functions.
I64 hi_times[8];
U8 *hi_pixels,*hi_depth;
F64 hi_beats[2][8]={{0,3.375,15.875,16,16.25,16.5,23.75,32.875},
                    {0,0.125,7.75,18.5,19.125,27.25,36.875,37.0}};

U0 HymnBlend(U8 *path,I64 n)
{
  CHashFun *fn;
  CHashGlblVar *var;
  U0 (*draw)(CTask *,CDC *);
  I64 i;
  F64 start,*base;
  CDC *dc;
  MusicSettingsRst;
  music.tempo=0.0;
  if (!ExeFile2(path,CCF_JUST_LOAD)) return;
  fn=HashFind("DrawIt",Fs->hash_table,HTT_FUN);
  var=HashFind("t0",Fs->hash_table,HTT_GLBL_VAR);
  if (!fn || !var) return;
  draw=fn->exe_addr;
  base=var->data_addr;
  *base=0.0;
  hi_pixels=MAlloc(8*640*480);
  hi_depth=NULL;
  if (!n) hi_depth=MAlloc(8*640*480*4);
  for (i=0;i<8;i++) {
    dc=DCNew(640,480);
    MemSet(dc->body,LTCYAN,640*480);
    Seed(1234567+i);
    music.last_Beat=hi_beats[n][i];
    start=tS;
    (*draw)(Fs,dc);
    hi_times[i]=ToI64((tS-start)*1000000);
    MemCpy(hi_pixels+i*640*480,dc->body,640*480);
    if (hi_depth)
      MemCpy(hi_depth+i*640*480*4,dc->depth_buf,640*480*4);
    DCDel(dc);
  }
  MusicSettingsRst;
  if (n)
    "HYBLEND%d %X %X %X\n",n,hi_pixels,hi_times,draw;
  else
    "HYBLEND%d %X %X %X\n",n,hi_pixels,hi_times,hi_depth;
}
