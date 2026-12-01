// Recording export from Terry A. Davis's Adam/Snd/SndFile.HC,
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c.
U0 SndFileProbeAdd(F64 tS,I8 ona)
{
  CSndData *d=CAlloc(sizeof(CSndData));
  d->tS=tS;
  d->ona=ona;
  QueIns(d,scrncast.snd_head.last);
}

U0 SndFileProbeNotes()
{
  SndFileProbeAdd(8.0,60);
  SndFileProbeAdd(8.03125,64);
  SndFileProbeAdd(8.0625,0);
  SndFileProbeAdd(8.09375,67);
  SndFileProbeAdd(8.125,0);
  scrncast.record=TRUE;
}

U0 SndFileProbeReport(U8 *name,I64 count)
{
  I64 i,size=0;
  U8 *data=FileRead(name,&size);
  U64 hash=0xCBF29CE484222325;
  if (data) {
    for (i=0;i<size;i++)
      hash=(hash^data[i])*0x100000001B3;
  }
  "SND %d %d %016X %d\n",count,size,hash,
      !scrncast.record && scrncast.snd_head.next==&scrncast.snd_head &&
      scrncast.snd_head.last==&scrncast.snd_head;
  Free(data);
}

U0 SndFileProbe()
{
  I64 n;
  scrncast.just_audio=TRUE;
  scrncast.record=TRUE;
  n=SndFileCreate("B:/SndEmpty");
  "SND empty %d %d\n",n,!scrncast.record && !FileFind("B:/SndEmpty000.SND");
  SndFileProbeNotes;
  n=SndFileCreate("B:/SndPlain.old");
  SndFileProbeReport("B:/SndPlain000.SND",n);
  SndFileProbeNotes;
  n=SndFileCreate("B:/SndFiltered",0.5,0.375,WF_SINE,0.0078125,0.25,-0.046875);
  SndFileProbeReport("B:/SndFiltered000.SND",n);
  SndFileProbeNotes;
  n=SndFileCreate("B:/SndDry",0.5,0,WF_SINE,0,0,-0.046875);
  SndFileProbeReport("B:/SndDry000.SND",n);
  SndFileProbeNotes;
  n=SndFileCreate("B:/SndAverage",0.5,0.375,WF_SINE,0,0,-0.046875);
  SndFileProbeReport("B:/SndAverage000.SND",n);
  SndFileProbeNotes;
  n=SndFileCreate("B:/SndReverb",0.5,0,WF_SINE,0.0078125,0.25,-0.046875);
  SndFileProbeReport("B:/SndReverb000.SND",n);
  SndFileProbeNotes;
  n=SndFileCreate("B:/SndShifted",0.75,0,WF_SQUARE,0,0,0.000125);
  SndFileProbeReport("B:/SndShifted000.SND",n);
  "SND done\n";
}

SndFileProbe;
