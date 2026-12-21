// Use an empty private pool so the task can still handle each exception.
U0 HeapExhaustProbe()
{
  I64 bits=0,flags=GetRFlags;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  U8 *src=StrNew("ok"),*p;

  try {
    p=MAlloc(32,hc);
    Free(p);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=1;
    Fs->catch_except=TRUE;
  }
  try {
    p=CAlloc(32,hc);
    Free(p);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=2;
    Fs->catch_except=TRUE;
  }
  try {
    p=MAllocAligned(32,16,hc);
    Free(p);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=4;
    Fs->catch_except=TRUE;
  }
  try {
    p=CAllocAligned(32,16,hc);
    Free(p);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=8;
    Fs->catch_except=TRUE;
  }
  try {
    p=MAllocIdent(src,hc);
    Free(p);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=16;
    Fs->catch_except=TRUE;
  }
  try {
    p=StrNew(src,hc);
    Free(p);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=32;
    Fs->catch_except=TRUE;
  }
  if (!MAllocIdent(NULL,hc) && !AMAllocIdent(NULL)) bits|=64;
  if (!Bt(&hc->locked_flags,HClf_LOCKED) &&
      !Bt(&bp->locked_flags,BPlf_LOCKED) &&
      !((GetRFlags^flags)&0x200) && !hc->used_u8s) bits|=128;
  Free(src);
  HeapCtrlDel(hc);
  Free(bp);
  "Heap exhaustion %X DONE\n",bits;
}

HeapExhaustProbe;
