class CAggregateScalarReg
{
  I64 location;
  U8 *metadata;
};

class CAggregateScalarNarrow
{
  U32 value;
};

CAggregateScalarReg aggregate_scalar_global={17,NULL};

Bool AggregateScalarValid(CAggregateScalarReg *regs,I64 i)
{
  return regs[i]>0 && regs[i].location!=I64_MAX;
}

I64 AggregateScalarRead(CAggregateScalarReg *p)
{
  return *p;
}

I64 AggregateScalarArg(I64 n)
{
  return n+1;
}

U0 AggregateScalarCheck()
{
  CAggregateScalarReg regs[4];
  CAggregateScalarNarrow words[3];
  I64 checks=0;
  regs[0].location=11;
  regs[1].location=-5;
  regs[2].location=0;
  regs[2].metadata=&checks;
  regs[3].location=I64_MAX;
  if (AggregateScalarValid(regs,0) && !AggregateScalarValid(regs,1) &&
      !AggregateScalarValid(regs,2) && !AggregateScalarValid(regs,3)) checks|=1;
  if (regs[1]<0 && 0<regs[0] && regs[1]<regs[0]) checks|=2;
  if (AggregateScalarRead(regs+1)==-5) checks|=4;
  if (!regs[2] && regs[0]) checks|=8;
  if (AggregateScalarArg(regs[1])==-4) checks|=16;
  if (regs[0]+regs[1]==6 && aggregate_scalar_global>16) checks|=32;
  words[0].value=1;
  words[1].value=0xFFFFFFFF;
  words[2].value=0;
  if (words[0]<0 && words[1]==0xFFFFFFFF) checks|=64;
  "Aggregate scalar %X DONE\n",checks;
}
AggregateScalarCheck;
