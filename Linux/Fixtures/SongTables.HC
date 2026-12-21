U0 SongTableFeed(CTask *owner)
{
  while (!progress4_max || !owner->popup_task)
    Sleep(1);
  GodHexIns("00000000000000000000000000000000");
}

U0 SongTables()
{
  CMakeSongSettings m;
  CTask *child;
  CDC *dc;
  I64 mask=0,j=0;
  U8 buf[32],*score,old;
  MemSet(&m,0,sizeof(m));
  MemSet(buf,0,sizeof(buf));
  m.octave=4;
  m.octave_state=5;
  InsNote(&m,buf,0,&j);
  InsNote(&m,buf,2,&j);
  InsNote(&m,buf,5,&j);
  if (j==4 && m.octave_state==4 && !StrCmp(buf,"4GAB")) mask|=1;
  m.rests=TRUE;
  InsNote(&m,buf,0,&j);
  InsNote(&m,buf,6,&j);
  InsNote(&m,buf,15,&j);
  if (j==8 && m.octave_state==5 && !StrCmp(buf,"4GABR5CG")) mask|=2;
  if (sizeof(CMakeSongSettings)==26 && offset(CMakeSongSettings.octave_state)==18 &&
      sizeof(god_simple_songs)==5 && sizeof(god_normal_songs)==5 &&
      sizeof(god_complex_songs)==9) mask|=4;
  if (god_simple_songs[4]==DUR_8_8 && god_normal_songs[0]==DUR_4 &&
      god_normal_songs[3]==DUR_3_3_3 && god_normal_songs[4]==DUR_16_16_16_16 &&
      god_complex_songs[4]==DUR_8DOT_16 && god_complex_songs[6]==DUR_8_16_16 &&
      god_complex_songs[7]==DUR_16_16_8) mask|=8;
  FifoU8Flush(god.doodle_fifo);
  GodDoodleBitsIns(5,3);
  if (GodDoodleBits(5)==24) mask|=16;
  GodDoodleHexIns(NULL);
  GodDoodleHexIns("a !5");
  if (GodDoodleBits(8)==0xA5 && !FifoU8Cnt(god.doodle_fifo)) mask|=32;
  dc=god.doodle_dc=DCNew(3,1);
  DCFill(dc,RED);
  dc->color=BLUE;
  GrPlot(dc,1,0);
  GodDoodleSmooth(0);
  if (GrPeek(dc,0,0)==RED && GrPeek(dc,1,0)==BLUE) mask|=64;
  GodDoodleSmooth(1);
  if (GrPeek(dc,0,0)==BLUE && GrPeek(dc,1,0)==RED &&
      GrPeek(dc,2,0)==BLUE && dc->color==BLUE) mask|=128;
  GodDoodleSmooth(4);
  if (GrPeek(dc,0,0)==BLUE && GrPeek(dc,1,0)==BLUE) mask|=256;
  GodDoodleSmooth(-1);
  if (GrPeek(dc,0,0)==BLACK && dc->color==BLUE) mask|=512;
  god.doodle_dc=NULL;
  DCDel(dc);
  old=god_normal_songs[0];
  god_normal_songs[0]=DUR_8_8;
  child=Spawn(&SongTableFeed,Fs,"Rhythm source",,Fs);
  score=GodSongStr;
  god_normal_songs[0]=old;
  if (score && !StrCmp(score,"5e4GGGGGGGGGGGGGGGG")) mask|=1024;
  if (!progress4 && !progress4_max && god_normal_songs[0]==DUR_4) mask|=2048;
  if (TaskValidate(child))
    Kill(child);
  Free(score);
  "Song tables %X DONE\n",mask;
}

SongTables;
