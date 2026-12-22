// Integer starting levels put sine and interpolation at truncation boundaries.
U0 SndBoundary(CSndWaveCtrl *swc,I64 wf)
{
  I64 i;
  I32 pcm[2];
  U64 hash=0xCBF29CE484222325;

  for (i=1;i<=1024;i++) {
    swc->phase=1.0;
    if (i&1) swc->phase=4.0;
    swc->last_y=i*1000001;
    swc->next_y=swc->last_y;
    swc->last_dydt=1.0;
    if (i&2) swc->last_dydt=-1.0;
    pcm[0]=pcm[1]=0;
    SndWaveAddBuf(swc,pcm,1,440.0,wf,1.0,1.0,0.25);
    hash=(hash^pcm[0])*0x100000001B3;
    hash=(hash^pcm[1])*0x100000001B3;
  }
  "Boundary %d %016X\n",wf,hash;
}

// Exercise the assignments to j and k in Terry A. Davis's SndWaveAddBuf.
U0 SndRoundingProbe()
{
  CSndWaveCtrl *swc=SndWaveCtrlNew(48000,32,2);
  I64 i,wf,top=Fstsw>>11&7,cw=Fstcw;
  I32 pcm[2];
  U64 phase,near=0x3E00000000200000;

  for (i=-1;i<=1;i++) {
    phase=0x400921FB54442D18+i;
    swc->phase(U64)=phase;
    pcm[0]=pcm[1]=0;
    SndWaveAddBuf(swc,pcm,1,24000.0,WF_SQUARE,1.0,1.0,near(F64));
    "Level %d %d %d %016X\n",i,pcm[0],pcm[1],swc->phase(U64);
  }
  for (wf=WF_TRI;wf<=WF_SAWTOOTH;wf++) {
    for (i=0;i<=4;i++) {
      if (i<2) phase=0x400921FB54442D18*i;
      else if (i==2) phase=0x400921FB54442D19;
      else if (i==3) phase=0x401921FB54442D18;
      else phase=0xBFF0000000000000;
      swc->phase(U64)=phase;
      swc->last_y=2147483647.0;
      swc->next_y=-2147483647.0;
      pcm[0]=pcm[1]=0;
      SndWaveAddBuf(swc,pcm,1,120000.0,wf,1.0,1.0,0.5);
      "Ramp %d %d %d %d %016X\n",wf,i,pcm[0],pcm[1],swc->phase(U64);
    }
  }
  for (wf=WF_SINE;wf<=WF_NOISE;wf++)
    SndBoundary(swc,wf);
  swc->phase(U64)=0x400921FB54442D18;
  swc->last_y=0.0;
  swc->next_y=1.0;
  pcm[0]=pcm[1]=0;
  SndWaveAddBuf(swc,pcm,1,440.0,WF_NOISE);
  "Noise %d %d %016X\n",pcm[0],pcm[1],swc->last_y(U64);
  SndWaveCtrlDel(swc);
  "Round %d %d DONE\n",top==(Fstsw>>11&7),cw==Fstcw;
}

SndRoundingProbe;
