// OptPass4 folds the last argument into its consumer. A change in the
// first argument is visible when that register or memory operand is read.
I64 mix_slot;
I64 MixSet(I64 noreg a,I64 noreg b)
{
  mix_slot=b;
  return a;
}
I64 MixMin()
{
  return MinI64(MixSet(5,8),mix_slot);
}
I64 MixMax()
{
  return MaxU64(MixSet(5,8),mix_slot);
}
I64 MixDiv(U64 noreg *p)
{
  return ModU64(MixSet(p,5),mix_slot);
}
U64 MixDivFrame(U64 noreg *p,U64 noreg d)
{
  return ModU64(MixSet(p,5),d);
}

U64 MixDivSmall(U64 noreg *p,U8 noreg d)
{
  return ModU64(MixSet(p,5),d);
}

I64 MixBit(I64 noreg *p)
{
  return Bts(MixSet(p,5),mix_slot);
}
U0 MixSwap(I64 noreg *p,I64 noreg *q)
{
  SwapI64(MixSet(p,q),mix_slot);
}
U0 MixIns(CQue noreg *p,CQue noreg *q)
{
  QueIns(MixSet(p,q),mix_slot);
}
U0 MixRev(CQue noreg *p,CQue noreg *q)
{
  QueInsRev(MixSet(p,q),mix_slot);
}
I64 MixFrame(I64 noreg b)
{
  return MinI64((b=8)-3,b);
}
I64 MixReg(I64 b)
{
  return MinI64((b=8)-3,b);
}

U0 MixPort()
{
  OutU8(MixSet(0x3FF,0x5A),mix_slot);
}

I64 MixFlip(I64 noreg *p)
{
  if (LBtc(MixSet(p,4),mix_slot)) return 11;
  return 12;
}

I64 MixLate(I64 noreg *p)
{
  LBts(MixSet(p,4),mix_slot);
  return *p;
}

I64 MixNested()
{
  return MixSet(30,9)+MinI64(MixSet(5,8),mix_slot);
}

I64 MixBranch()
{
  I64 r=0;
  if (Bt(&mix_slot,0)) r|=1;
  if (!Bt(&mix_slot,1)) r|=2;
  if (Bt(&mix_slot,7)) r|=4;
  if (Bt(&mix_slot,8)) r|=8;
  if (Bt(&mix_slot,63)) r|=16;
  return r;
}

U0 MixTest()
{
  I64 bits=0,a,b,c,r,saved;
  CQue x,y,z;
  mix_slot=3;
  if (MixMin==5) bits|=1;
  mix_slot=3;
  if (MixMax==8) bits|=2;
  mix_slot=7; a=23;
  r=MixDiv(&a);
  if (a==4 && r==3) bits|=4;
  mix_slot=3; a=0;
  if (!MixBit(&a) && a==32) bits|=8;
  a=1; b=2; c=3; mix_slot=&b;
  MixSwap(&a,&c);
  if (a==3 && b==2 && c==1) bits|=16;
  QueInit(&y); QueInit(&z);
  mix_slot=&y;
  MixIns(&x,&z);
  if (x.last==&z && z.next==&x && y.next==&y) bits|=32;
  QueInit(&y); QueInit(&z);
  mix_slot=&y;
  MixRev(&x,&z);
  if (x.next==&z && z.last==&x && y.last==&y) bits|=64;
  if (MixFrame(3)==5) bits|=128;
  if (MixReg(3)==5) bits|=256;
  saved=InU8(0x3FF);
  mix_slot=0xA5;
  MixPort;
  if (InU8(0x3FF)==0x5A) bits|=512;
  OutU8(0x3FF,saved);
  mix_slot=3; a=16;
  if (MixFlip(&a)==11 && !a) bits|=1024;
  mix_slot=3; a=0;
  if (MixLate(&a)==16) bits|=2048;
  if (MixNested==35) bits|=4096;
  a=23;
  r=MixDivFrame(&a,5);
  if (a==4 && r==3) bits|=8192;
  a=23;
  r=MixDivSmall(&a,5);
  if (a==4 && r==3) bits|=16384;
  mix_slot=0x8000000000000181;
  r=MixBranch;
  mix_slot=2;
  if (r==31 && !MixBranch) bits|=32768;
  "Folded pairs %X DONE\n",bits;
}
MixTest;
