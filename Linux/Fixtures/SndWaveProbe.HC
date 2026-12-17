U64 SndWaveHash(U8 *buf,I64 size)
{
  U64 h=0xCBF29CE484222325;
  I64 i;
  for (i=0;i<size;i++)
    h=(h^buf[i])*0x100000001B3;
  return h;
}

U0 SndWaveMix(I64 sample_rate,I64 bits,I64 channels,I64 waveform)
{
  CSndWaveCtrl *swc=SndWaveCtrlNew(sample_rate,bits,channels);
  U8 buf[144];
  I64 i,width=4;
  F64 freq1=4000.0,freq2=3250.0;

  for (i=0;i<sizeof(buf);i++)
    buf[i]=3*i+37;
  swc->freq_multiplier=0.5;
  swc->amp_multiplier=0.5;
  swc->phase=-1.0;
  if (bits==16)
    width=2;
  if (sample_rate==44100) {
    freq1=35001.0;
    freq2=17305.0;
  }
  SndWaveAddBuf(swc,buf+1,7,freq1,waveform,0.5,1.0,0.25);
  SndWaveAddBuf(swc,buf+1+width*7*channels,10,
    freq2,waveform,2.0,0.5,1.0);
  "PCM %d %d %d %016X %016X\n",
    bits,channels,waveform,SndWaveHash(buf,sizeof(buf)),swc->phase(U64);
  if (bits==32 && waveform==WF_NOISE)
    "PCM state %d %016X %016X %016X\n",waveform,swc->last_y(U64),
      swc->last_dydt(U64),swc->next_y(U64);
  SndWaveCtrlDel(swc);
}

U0 SndWaveRate(I64 rate)
{
  I64 wf;
  for (wf=WF_SQUARE;wf<WF_WAVEFORMS_NUM;wf++) {
    SndWaveMix(rate,16,1,wf);
    SndWaveMix(rate,24,2,wf);
    SndWaveMix(rate,32,2,wf);
  }
}

U0 SndWaveNotes()
{
  I64 i;
  U64 h=0xCBF29CE484222325;
  F64 freq;
  for (i=-128;i<128;i++) {
    freq=Ona2Freq(i);
    h=(h^freq(U64))*0x100000001B3;
    if (i==13 || i==49 || i==60 || i==61 || i==73 || i==85 || i==97)
      "PCM note %d %016X %d\n",i,freq(U64),Freq2Ona(freq);
  }
  "PCM note hash %016X\n",h;
}

U0 SndWaveProbe()
{
  CSndWaveCtrl *swc=SndWaveCtrlNew;
  I64 checks=0,seed=Fs->rand_seed;
  Bool old=LBts(&Fs->task_flags,TASKf_NONTIMER_RAND);
  U32 sentinel=0x11223344;
  I16 stereo[2];
  Fs->rand_seed=0x44332211;

  if (sizeof(CSndWaveCtrl)==72 && offset(CSndWaveCtrl.next_y)==64 &&
      swc->sample_rate==8000 && swc->sample_bits==24 && swc->channels==2 &&
      swc->freq_multiplier==1.0 && swc->amp_multiplier==1.0 &&
      swc->last_dydt==1.0 && !swc->phase && !swc->last_y && !swc->next_y &&
      WF_NULL==0 && WF_WAVEFORMS_NUM==6)
    checks|=1;
  SndWaveAddBuf(NULL,&sentinel,1,1000.0);
  if (sentinel==0x11223344)
    checks|=2;
  swc->last_y=3.0;
  swc->last_dydt=-1.0;
  swc->next_y=7.0;
  swc->phase=2.0;
  SndWaveAddBuf(swc,&sentinel,1,1000.0,,0.0);
  if (sentinel==0x11223344 && !swc->phase && !swc->last_y &&
      swc->last_dydt==1.0 && swc->next_y==7.0)
    checks|=4;
  swc->freq_multiplier=0.0;
  SndWaveAddBuf(swc,&sentinel,1,1000.0);
  if (sentinel==0x11223344 && !swc->phase && !swc->last_y)
    checks|=8;
  SndWaveCtrlDel(swc);
  swc=SndWaveCtrlNew(48000,16,2);
  stereo[0]=stereo[1]=0;
  SndWaveAddBuf(swc,stereo,1,1000.0,WF_SQUARE,1.0,0.0,0.5);
  if (!stereo[0] && stereo[1]==16383)
    checks|=16;
  SndWaveCtrlDel(swc);
  SndWaveRate(8000);
  Fs->rand_seed=0x44332211;
  "PCM rate 44100\n";
  SndWaveRate(44100);
  SndWaveNotes;
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,old);
  "PCM done %X\n",checks;
}

SndWaveProbe;
