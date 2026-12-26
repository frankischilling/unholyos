// Terry A. Davis's Adam/Snd/SndFile.HC consumes the queue before FileWrite.
U0 SndSilentBuffer()
{
  CSndData *d=CAlloc(sizeof(CSndData));
  d->tS=1.0;
  QueIns(d,scrncast.snd_head.last);
  d=CAlloc(sizeof(CSndData));
  d->tS=1.03125;
  QueIns(d,scrncast.snd_head.last);
}

U0 SndFileErrors()
{
  I64 bits=0,error=0,n,flags,i;
  U8 *saved=DirCur,*name="B:/SERR000.SND",*bytes;
  CDrv *dv=Let2Drv('B');
  CBlkDev *bd=dv->bd;
  if (bd->type!=BDT_RAM || Let2Drv('Q',FALSE)) throw('Drv');
  flags=bd->flags;
  scrncast.just_audio=TRUE;
  SndSilentBuffer;
  try {
    SndFileCreate("Q:/SERR");
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='Drv') bits|=1;
  if (scrncast.snd_head.next==&scrncast.snd_head &&
        scrncast.snd_head.last==&scrncast.snd_head && !scrncast.record) bits|=2;
  error=0;
  SndSilentBuffer;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    SndFileCreate("B:/SERR");
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  if (error=='BlkDev') bits|=4;
  if (Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/") &&
        !dv->owning_task && !bd->owning_task && !FileFind(name)) bits|=8;
  if (scrncast.snd_head.next==&scrncast.snd_head &&
        scrncast.snd_head.last==&scrncast.snd_head && !scrncast.record) bits|=16;
  SndSilentBuffer;
  if (SndFileCreate("B:/SERR.old",0.0)==251) bits|=32;
  bytes=FileRead(name,&n);
  if (bytes && n==526 && bytes(U32 *)[0]==0x646e732e) {
    bits|=64;
    i=24;
    while (i<n && !bytes[i]) i++;
    if (i==n) bits|=128;
  }
  Free(bytes);
  Del(name,,,FALSE);
  Cd(saved);
  Free(saved);
  "SND errors %X DONE\n",bits;
}

SndFileErrors;
