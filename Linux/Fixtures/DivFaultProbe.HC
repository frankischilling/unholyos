// Exercises Terry A. Davis's IntDivZero from Kernel/KInts.HC.

I64 DivFaultOp(I64 op,I64 a,I64 b)
{
  switch (op) {
    case 0: return a/b;
    case 1: return a%b;
    case 2: return a(U64)/b(U64);
    case 3: return a(U64)%b(U64);
  }
  return 0;
}

Bool DivFaultCatch(I64 op,I64 a,I64 b)
{
  I64 noreg phase=0,modrm=0x38;
  U8 *rip;
  if (op>=2)
    modrm=0x30;
  try {
    try {
      DivFaultOp(op,a,b);
    } catch {
      rip=Fs->except_callers[1];
      if (Fs->except_ch=='DivZero' && rip && rip[0]>=0x48 &&
          rip[0]<=0x4F && rip[1]==0xF7 && (rip[2]&0x38)==modrm)
        phase=1;
      Fs->catch_except=FALSE;
    }
  } catch {
    if (phase==1 && Fs->except_ch=='DivZero')
      phase=2;
    Fs->catch_except=TRUE;
  }
  return phase==2;
}

U0 DivFaultProbe()
{
  I64 i,checks=0,flags=GetRFlags;
  CExcept *saved=Fs->last_except;
  for (i=0;i<4;i++)
    if (DivFaultCatch(i,41,0))
      checks|=1<<i;
  if (DivFaultCatch(0,0x8000000000000000,-1))
    checks|=0x10;
  if (DivFaultCatch(1,0x8000000000000000,-1))
    checks|=0x20;
  if (DivFaultOp(0,-15,4)==-3 && DivFaultOp(1,-15,4)==-3 &&
      DivFaultOp(2,-1,2)==0x7FFFFFFFFFFFFFFF && DivFaultOp(3,-1,2)==1)
    checks|=0x40;
  if (Fs->last_except==saved && !((GetRFlags^flags)&0x200))
    checks|=0x80;
  "Divide fault %X\n",checks;
}

DivFaultProbe;
