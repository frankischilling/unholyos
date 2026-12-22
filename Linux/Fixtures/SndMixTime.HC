// Use the buffer length from Terry A. Davis's supplemental HDFillBuf.
U0 SndMixTime(U64 *result,I64 bits,I64 channels,I64 wf,F64 left=1.0,F64 right=1.0)
{
  I64 i,j,t,size=512*channels*4;
  U8 *buf;
  CSndWaveCtrl *swc;
  U64 hash;

  if (bits==16) size/=2;
  size+=2;
  buf=MAlloc(size);
  for (j=0;j<7;j++) {
    swc=SndWaveCtrlNew(48000,bits,channels);
    MemSet(buf,0xA5,size);
    t=GetTSC;
    for (i=0;i<256;i++)
      SndWaveAddBuf(swc,buf+1,512,440.0,wf,0.75,left,right);
    t=GetTSC-t;
    hash=0xCBF29CE484222325;
    for (i=0;i<size;i++)
      hash=(hash^buf[i])*0x100000001B3;
    "Mix %d %d %d %d %016X %016X\n",bits,channels,wf,t,hash,swc->phase(U64);
    if (!j) {
      result[0]=hash;
      result[1]=swc->phase(U64);
    } else if (result[0]!=hash || result[1]!=swc->phase(U64))
      result[0]=0;
    SndWaveCtrlDel(swc);
  }
  Free(buf);
}

U0 SndMixProbe()
{
  U64 result[8];
  I64 i;
  SndMixTime(result,16,1,WF_SQUARE);
  SndMixTime(result+2,24,2,WF_SINE);
  SndMixTime(result+4,32,2,WF_SAWTOOTH,0.5,0.25);
  SndMixTime(result+6,24,2,WF_TRI,0.5,0.5);
  for (i=0;i<8;i+=2)
    "Mix result %016X %016X\n",result[i],result[i+1];
  "Mix DONE\n";
}

SndMixProbe;
