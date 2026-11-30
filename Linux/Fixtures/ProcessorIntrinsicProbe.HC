_intern 0x15 CTask *ProbeIntrinsicFs();
_intern 0x17 CCPU *ProbeIntrinsicGs();

I64 ProbeCarryAdd(U64 low)
{
  U64 high=2;
  low+=1<<58;
  high+=Carry;
  return high;
}

Bool ProbeCarryUnit(U64 low)
{
  I64 up,down;
  asm { CLC }
  low+=1;
  up=Carry;
  asm { STC }
  low-=1;
  down=Carry;
  return !up && down==1;
}

I64 ProbeCarryShift(U64 low)
{
  low<<=1;
  return Carry;
}

I64 ProbeExplicitFlags(I64 bit)
{
  I64 old=GetRFlags,now;
  SetRFlags((old&~1)|bit);
  now=Carry;
  SetRFlags(old);
  return now;
}

I64 ProbeAccumulator(I64 value)
{
  I64 observed;
  SetRAX(value);
  observed=GetRAX;
  return observed;
}

I64 ProbeStackPop(I64 value)
{
  Push(value);
  return Pop;
}

Bool ProbeStackAssignment()
{
  I64 slot=0,out=0;
  I64 *p=&slot;
  Push(p);
  out=Pop;
  return out==p && !slot;
}

I64 ProbeStackExpression()
{
  Push(10);
  Push(20);
  return Pop+Pop;
}

I64 ProbeFrameRoundTrip()
{
  asm {
    MOV RDX,RBP
    MOV RAX,0xA55A
  }
  SetRBP(GetRAX);
  GetRBP;
  asm { MOV RBP,RDX }
  return GetRAX;
}

I64 ProbeStackDelta()
{
  asm {
    MOV RDX,RSP
    LEA RAX,-16[RSP]
  }
  SetRSP(GetRAX);
  GetRSP;
  asm {
    MOV RSP,RDX
    SUB RAX,RDX
  }
  return GetRAX;
}

U0 ProcessorIntrinsicProbe()
{
  I64 checks=0,number=0x1234;
  if (ProbeCarryAdd(-1)==3 && ProbeCarryAdd(2)==2 && ProbeCarryUnit(5)) checks|=1;
  if (ProbeCarryShift(-1)==1 && !ProbeCarryShift(2)) checks|=2;
  if (ProbeExplicitFlags(1)==1 && !ProbeExplicitFlags(0)) checks|=4;
  if (ProbeAccumulator(0x5AA55)==0x5AA55) checks|=8;
  if (ProbeStackPop(0x1122)==0x1122) checks|=16;
  if (ProbeStackAssignment) checks|=32;
  if (ProbeStackExpression==30) checks|=64;
  if (ProbeFrameRoundTrip==0xA55A) checks|=128;
  if (ProbeStackDelta==-16) checks|=256;
  CLFlush(&number);
  InvlPg(&number);
  if (number==0x1234) checks|=512;
  if (ProbeIntrinsicFs==Fs && ProbeIntrinsicGs==Gs) checks|=1024;
  "Processor intrinsics %X DONE\n",checks;
}
ProcessorIntrinsicProbe;
