U64 SndWaveHash(U8 *buf,I64 size)
{
  U64 h=0xCBF29CE484222325;
  I64 i;
  for (i=0;i<size;i++)
    h=(h^buf[i])*0x100000001B3;
  return h;
}

U0 SndWaveMix(I64 bits,I64 channels,I64 waveform)
{
  CSndWaveCtrl *swc=SndWaveCtrlNew(8000,bits,channels);
  U8 buf[144];
  I64 i,width=4;

  for (i=0;i<sizeof(buf);i++)
    buf[i]=3*i+37;
  swc->freq_multiplier=0.5;
  swc->amp_multiplier=0.5;
  swc->phase=-1.0;
  if (bits==16)
    width=2;
  SndWaveAddBuf(swc,buf+1,7,4000.0,waveform,0.5,1.0,0.25);
  SndWaveAddBuf(swc,buf+1+width*7*channels,10,
    3250.0,waveform,2.0,0.5,1.0);
  "PCM %d %d %d %016X %016X\n",
    bits,channels,waveform,SndWaveHash(buf,sizeof(buf)),swc->phase(U64);
  SndWaveCtrlDel(swc);
}

U0 SndWaveProbe()
{
  CSndWaveCtrl *swc=SndWaveCtrlNew;
  I64 wf,checks=0,seed=Fs->rand_seed;
  Bool old=LBts(&Fs->task_flags,TASKf_NONTIMER_RAND);
  U32 sentinel=0x11223344;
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
  for (wf=WF_SQUARE;wf<WF_WAVEFORMS_NUM;wf++) {
    SndWaveMix(16,1,wf);
    SndWaveMix(24,2,wf);
    SndWaveMix(32,2,wf);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,old);
  "PCM done %X\n",checks;
}

SndWaveProbe;
