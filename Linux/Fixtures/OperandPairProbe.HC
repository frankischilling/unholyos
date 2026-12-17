// OptPass6.HC assigns R9 to the first computed argument on the virtual
// stack. A direct call trusts its mask even when inline assembly writes R9.
I64 ip_calls;

I64 IPMark(I64 noreg x)
{
  ip_calls=2;
  return x;
}

I64 IPClobber(I64 noreg x,I64 noreg y)
{
  ip_calls=ip_calls*10+1;
  asm { MOV R9,U64 &y[RBP] }
  return x;
}

U0 IPSwap(I64 noreg *a,I64 noreg *b,I64 noreg *c)
{
  SwapI64(IPClobber(a,c),IPMark(b));
}

U0 IPIns(CQue noreg *a,CQue noreg *b,CQue noreg *c)
{
  QueIns(IPClobber(a,c),IPMark(b));
}

U0 IPRev(CQue noreg *a,CQue noreg *b,CQue noreg *c)
{
  QueInsRev(IPClobber(a,c),IPMark(b));
}

U64 IPDiv(U64 noreg *a,U64 noreg b,U64 noreg c)
{
  return ModU64(IPClobber(a,c),IPMark(b));
}

U0 IPIndirect(I64 noreg *a,I64 noreg *b,I64 noreg *c)
{
  I64 noreg (*fn)(I64 p,I64 q);
  fn=&IPClobber;
  SwapI64((*fn)(a,c),IPMark(b));
}

U0 IPNarrow(I64 noreg *a,I64 noreg *b,I64 noreg *c)
{
  SwapU8(IPClobber(a,c),IPMark(b));
  SwapU16(IPClobber(a,c),IPMark(b));
  SwapU32(IPClobber(a,c),IPMark(b));
}

U0 IPPort()
{
  OutU8(IPClobber(0x3FF,0x5A),IPMark(0xA5));
}

U64 IPNested(U64 noreg *p,U64 noreg d,U64 noreg z)
{
  return IPMark(100)+ModU64(IPClobber(p,z),IPMark(d));
}

U0 IPTest()
{
  I64 a=1,b=2,c=3,bits=0;
  U64 v=23,r;
  CQue x,y,z;
  I64 saved;
  IPSwap(&a,&b,&c);
  if (a==3 && b==2 && c==1 && ip_calls==21) bits|=1;
  QueInit(&y); QueInit(&z);
  IPIns(&x,&y,&z);
  if (x.last==&z && z.next==&x && y.next==&y && ip_calls==21) bits|=2;
  QueInit(&y); QueInit(&z);
  IPRev(&x,&y,&z);
  if (x.next==&z && z.last==&x && y.last==&y && ip_calls==21) bits|=4;
  r=IPDiv(&v,7,5);
  if (v==4 && r==3 && ip_calls==21) bits|=8;
  a=1; b=2; c=3;
  IPIndirect(&a,&b,&c);
  if (a==2 && b==1 && c==3 && ip_calls==21) bits|=16;
  a=0x1122334455667788; c=0xAABBCCDDEEFF0011;
  IPNarrow(&a,&b,&c);
  if (a==0x11223344EEFF7711 && b==1 && c==0xAABBCCDD55660088) bits|=32;
  saved=InU8(0x3FF);
  IPPort;
  if (InU8(0x3FF)==0x5A && ip_calls==21) bits|=64;
  OutU8(0x3FF,saved);
  v=23;
  r=IPNested(&v,7,5);
  "Pairs %X nested %d %d DONE\n",bits,v,r;
}

IPTest;
