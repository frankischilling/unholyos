// The project imports HashFind. Only the JIT has a live entry while
// it reads directives. The module test always runs on the test DVD.
#ifaot
#define MP_CHECK_IMAGE 1
#else
#if (HashFind("__unholyos_sysv.MSize",Fs->hash_table,HTT_EXPORT_SYS_SYM))
#define MP_CHECK_IMAGE 1
#endif
#endif
U0 (*mp_play)(U8 *notes,U8 *words),(*mp_reset)();
F64 (*mp_beat)();
U8 *(*mp_note_len)(U8 *st);

#ifdef MP_CHECK_IMAGE
#include "::/Linux/KernelImageEntry.HC"
#endif

U0 MPBind()
{
  mp_play=&Play;
  mp_reset=&MusicSettingsRst;
  mp_beat=&Beat;
  mp_note_len=&MusicSetNoteLen;
#ifdef MP_CHECK_IMAGE
  if (mp_play!=KernelImageEntry("Play") || mp_reset!=KernelImageEntry("MusicSettingsRst") ||
      mp_beat!=KernelImageEntry("Beat") || mp_note_len!=KernelImageEntry("MusicSetNoteLen"))
    throw('MPEntry');
#endif
}

U0 MPMod(U8 *st)
{
  (*mp_reset)();
  (*mp_note_len)(st);
  "MP %s %X\n",st,music.note_len(I64);
}

U0 MPPlayPrecision(I64 index,F64 note_len,F64 tempo,F64 stacatto)
{
  music.note_len=note_len;
  music.tempo=tempo;
  music.stacatto_factor=stacatto;
  music.tM_correction=0;
  (*mp_play)("AA",NULL);
  "MP play %d %X %d\n",index,music.tM_correction(I64),music.play_note_num;
}

U0 MPBeatPrecision()
{
  F64 value;
  PUSHFD
  CLI
  music.tM_correction=-cnts.jiffies;
  music.last_tM(I64)=0xBFF0000002000000;
  music.tempo(I64)=0x3FF0000002000000;
  music.last_Beat=-1;
  value=(*mp_beat)();
  POPFD
  "MP beat %X\n",value(I64);
}

U0 MPClockLock()
{
  I64 mask=0;
  F64 value;
  PUSHFD
  CLI
  music.tempo=0;
  music.last_Beat=7;
  if (mp_cnt==1)
    LBts(&sys_semas[SEMA_TMBEAT],0);
  value=(*mp_beat)();
  if (value==7 && music.last_Beat==7)
    mask|=1;
  if (!(GetRFlags & 0x200) && !Bt(&sys_semas[SEMA_TMBEAT],0))
    mask|=2;
  if (mp_cnt==1)
    LBts(&sys_semas[SEMA_TMBEAT],0);
  (*mp_reset)();
  if (!music.last_Beat && music.tempo==2.5)
    mask|=4;
  if (!(GetRFlags & 0x200) && !Bt(&sys_semas[SEMA_TMBEAT],0))
    mask|=8;
  POPFD
  "MP clock %X\n",mask;
}

U0 MPMusicTime()
{
  F64 (*time_fn)();
  F64 a,b,c,old_correction=music.tM_correction;
  I64 old_jiffies;
  time_fn=&tM;
#ifdef MP_CHECK_IMAGE
  if (time_fn!=KernelImageEntry("tM"))
    throw('MPEntry');
#endif
  PUSHFD
  CLI
  old_jiffies=cnts.jiffies;
  cnts.jiffies=1000;
  music.tM_correction(I64)=0xBD30000000000000;
  a=(*time_fn)();
  cnts.jiffies=1500;
  music.tM_correction(I64)=0x3D40000000000000;
  b=(*time_fn)();
  cnts.jiffies=4096;
  music.tM_correction(I64)=0x3D78000000000000;
  c=(*time_fn)();
  cnts.jiffies=old_jiffies;
  music.tM_correction=old_correction;
  POPFD
  "MP time %X %X %X\n",a(I64),b(I64),c(I64);
}

Bool MPTone(U8 *score,I64 key,I64 notes=1)
{
  Play(score);
  return scrncast.ona==key && music.play_note_num==notes;
}

U0 MPNotation()
{
  I64 bits=0,i,note,hc=adam_task->code_heap,old_c=music.note_map[2];
  U8 low[5];
  Bool muted=Mute(FALSE);
  StrCpy(low,"(4 #");
  music.mute=FALSE;
  music.tempo=1e6;
  if (MPTone("(M3/84qC",51) && music.meter_top==3 && music.meter_bottom==8)
    bits|=1;
  if (MPTone("(4B#",63) && MPTone("(4Cb",50)) bits|=2;
  if (MPTone("(4q@",111) && MPTone("(4h@",112)) bits|=4;
  if (MPTone("(4q@#",112) && MPTone("(4q?",32)) bits|=8;
  if (MPTone("(4q:b",59) && MPTone("(4q/#",61)) bits|=16;
  if (MPTone("(4qX",0) && MPTone("(4q\xE9#",0,2)) bits|=32;
  for (i=1;i<=32;i++) {
    low[2]=i;
    note=0;
    // The native global has no live heap links. The owner is within
    // the preceding 32 bytes only with the short header.
    if (sizeof(CMemUsed)==16 && 17<=i<=24) note=hc.u8[i-17];
    if (i==25) note=sizeof(CMusicGlbls)+sizeof(CMemUsed);
    Play(low);
    if (scrncast.ona(U8)!=(Note2Ona(note+1)&255) || music.play_note_num!=1) break;
  }
  if (i==33) bits|=64;
  music.note_map[2]=5;
  if (MPTone("(4C",53)) bits|=128;
  music.note_map[2]=old_c;
  if (Note2Ona(137)==185 && Note2Ona(240)==288 && Note2Ona(-130,-4)==-166 &&
      Note2Ona(3,0x7FFFFFFFFFFFFFFF)==-9 && Ona2Note(137)==-11 &&
      Ona2Octave(137)==-10) bits|=256;
  Snd;
  Mute(muted);
  music.note_len(I64)=0x7FEFFFFFFFFFFFFF;
  MusicSetNoteLen("t");
  "MP notation %X %X\n",bits,music.note_len(I64);
  MusicSettingsRst;
}

U0 MusicPrecision()
{
  F64 a=0.25,b=0.9,c=2.5,tiny;
  I64 old_mute=music.mute(U8);
  F64 old_correction=music.tM_correction;
  MPBind;
  "MP initial %X %X %X\n",music.note_len(I64),music.tempo(I64),music.stacatto_factor(I64);
  music.note_len=0;
  music.tempo=0;
  music.stacatto_factor=0;
  (*mp_reset)();
  "MP reset %X %X %X\n",music.note_len(I64),music.tempo(I64),music.stacatto_factor(I64);
  "MP literal %X %X %X\n",a(I64),c(I64),b(I64);
  MPMod("w"); MPMod("h"); MPMod("q"); MPMod("e"); MPMod("s");
  MPMod("wt"); MPMod("ht"); MPMod("qt"); MPMod("et"); MPMod("st");
  MPMod("w."); MPMod("h."); MPMod("q."); MPMod("e."); MPMod("s.");
  MPMod("wt."); MPMod("ht."); MPMod("qt."); MPMod("et."); MPMod("st.");
  MPMod("w.t"); MPMod("h.t"); MPMod("q.t"); MPMod("e.t"); MPMod("s.t");
  MPMod("qtt"); MPMod("stt"); MPMod("q.."); MPMod("s..");
  MPNotation;
  music.mute=TRUE;
  MPPlayPrecision(1,0.31,307.5,0.37);
  MPPlayPrecision(2,0.29,241.0,0.15);
  MPPlayPrecision(3,0.07,119.0,0.51);
  MPPlayPrecision(4,0.22,495.0,0.1);
  MPPlayPrecision(5,0.71,817.0,0.125);
  MPPlayPrecision(6,0.16,83.0,0.21875);
  tiny(I64)=0x3CA8000000000000;
  MPPlayPrecision(7,3.0,1000.0,tiny);
  MPBeatPrecision;
  Refresh(1,TRUE);
  MPClockLock;
  MPMusicTime;
  music.tM_correction=old_correction;
  music.mute(U8)=old_mute;
  (*mp_reset)();
  "MP DONE\n";
}
MusicPrecision;
