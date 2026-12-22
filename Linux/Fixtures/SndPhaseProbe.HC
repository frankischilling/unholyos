// Terry A. Davis's split Adam/Snd/SndMath.HC and SndFile.HC.
U0 SndPhaseProbe()
{
  CHashFun *f=HashFind("SinPhaseCont",Fs->hash_table,HTT_FUN);
  F64 (*phase)(F64,F64,F64,F64);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  CSndWaveCtrl *swc;
  CFileSND s;
  I64 bits=0,stk=GetRSP;
  F64 a=0,b=0,c=0,d=0,e=0,g=0;

  if (f && f->exe_addr && f->arg_cnt==4 && !(f->type&HTF_PUBLIC)) bits|=1;
  if (f && f->exe_addr) {
    phase=f->exe_addr;
    a=(*phase)(1.0,1.0,2.0,0.0);
    b=(*phase)(1.0,-1.0,2.0,0.25);
    c=(*phase)(-5.0,-1.0,4.0,-0.5);
    d=(*phase)(5.0,0.0,4.0,0.5);
    e=(*phase)(-1.0,1.0,3.0,-0.25);
    g=(*phase)(0.0,-1.0,2.0,1.0);
    if (stk==GetRSP) bits|=2;
  }
  if (sizeof(CFileSND)==26 && offset(CFileSND.body)==24 &&
      SNDFILE_SAMPLE_RATE==8000 && SND_FILE_DATA_MAX==0x7FFFFF00) bits|=4;
  s.signature=0x646E732E;
  s.offset=24;
  s.data_size=2;
  s.coding=3;
  s.sample_rate=SNDFILE_SAMPLE_RATE;
  s.channels=1;
  s.body[0]=-1234;
  if (s(U32)==0x646E732E && (&s)(U32 *)[1]==24 && (&s)(U32 *)[2]==2 &&
      (&s)(U32 *)[3]==3 && (&s)(U32 *)[4]==8000 && (&s)(U32 *)[5]==1 &&
      (&s)(I16 *)[12]==-1234) bits|=8;
  try {
    swc=SndWaveCtrlNew(,,,hc);
    SndWaveCtrlDel(swc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=16;
    Fs->catch_except=TRUE;
  }
  if (!hc->used_u8s && !Bt(&hc->locked_flags,HClf_LOCKED) &&
      !Bt(&bp->locked_flags,BPlf_LOCKED)) bits|=32;
  HeapCtrlDel(hc);
  Free(bp);
  "Phases %016X %016X %016X\n",a(U64),b(U64),c(U64);
  "Offset %016X %016X %016X\n",d(U64),e(U64),g(U64);
  "Snd phase %X DONE\n",bits;
}

SndPhaseProbe;
