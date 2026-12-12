// Run Terry A. Davis's Sup1HDAudio/Examples/Synth.HC without a codec.
CDC *sy_dc;
I64 sy_times[3];

U0 SynthProbe()
{
  I64 i;
  F64 start;
  CTask *task=CAlloc(sizeof(CTask));
  task->pix_width=320;
  task->pix_height=200;
  sy_dc=DCNew(320,200);
  mode=-1;
  my_ms_down=FALSE;
  synth_done=FALSE;
  fq_scale=el_scale=0.02;
  snd_vol=0.1;
  Line(NULL,0,-1500,0,512,1700,0,&WFPlot);
  Line(NULL,512,1700,0,2047,-720,0,&WFPlot);
  Line(NULL,0,450,0,2047,-965,0,&FQPlot);
  Line(NULL,2047,-1213,0,0,1619,0,&ELPlot);
  for (i=0;i<BUF_NUM;i++)
    SynthFillBuf(&my_buf[i*SND_BUF_LEN],i);
  for (i=0;i<3;i++) {
    DCFill(sy_dc,WHITE);
    start=tS;
    DrawIt(task,sy_dc);
    sy_times[i]=ToI64((tS-start)*1000000);
  }
  Free(task);
  "SYDATA %X %X %X\n",waveform_buf,frequency_buf,envelope_buf;
}

SynthProbe;
