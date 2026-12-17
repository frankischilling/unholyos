// A direct call can overwrite OptPass6's live R9 slot with inline assembly.
// The indirect call must spill it, and a nested operation uses the stack.
I64 ib_calls;

I64 IBMark(I64 noreg x)
{
  ib_calls=2;
  return x;
}

I64 IBClobber(I64 noreg x,I64 noreg y)
{
  ib_calls=ib_calls*10+1;
  asm { MOV R9,U64 &y[RBP] }
  return x;
}

I64 IBTestBit(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  return Bt(IBClobber(a,c),IBMark(b));
}

I64 IBSet(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  return Bts(IBClobber(a,c),IBMark(b));
}

I64 IBReset(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  return Btr(IBClobber(a,c),IBMark(b));
}

I64 IBFlip(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  return Btc(IBClobber(a,c),IBMark(b));
}

I64 IBLock(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  return LBts(IBClobber(a,c),IBMark(b));
}

U0 IBVoid(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  LBtc(IBClobber(a,c),IBMark(b));
}

I64 IBIndirect(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  I64 noreg (*fn)(I64 p,I64 q);
  fn=&IBClobber;
  return LBtr((*fn)(a,c),IBMark(b));
}

I64 IBNested(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  return IBMark(32)+Bt(IBClobber(a,c),IBMark(b));
}

I64 IBBranch(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  if (LBtc(IBClobber(a,c),IBMark(b)))
    return 11;
  return 12;
}

I64 IBBack(I64 noreg *a,I64 noreg b,I64 noreg c)
{
  if (!LBtr(IBClobber(a,c),IBMark(b)))
    return 13;
  return 14;
}

U0 IBTest()
{
  I64 a=8,bits=0,r,q[3];
  if (IBTestBit(&a,1,3) && a==8 && ib_calls==21) bits|=1;
  a=2;
  if (!IBSet(&a,1,3) && a==10 && ib_calls==21) bits|=2;
  a=10;
  if (IBReset(&a,1,3) && a==2 && ib_calls==21) bits|=4;
  a=10;
  if (IBFlip(&a,1,3) && a==2 && ib_calls==21) bits|=8;
  a=2;
  if (!IBLock(&a,1,3) && a==10 && ib_calls==21) bits|=16;
  a=10;
  IBVoid(&a,1,3);
  if (a==2 && ib_calls==21) bits|=32;
  a=10;
  if (IBIndirect(&a,1,3) && a==8 && ib_calls==21) bits|=64;
  a=8;
  r=IBNested(&a,1,3);
  if (r==3 && ib_calls==21) bits|=128;
  q[0]=q[1]=q[2]=0;
  q[2]=8;
  if (IBBranch(&q[1],1,67)==11 && !q[2] && !q[1] &&
      IBBranch(&q[1],1,67)==12 && q[2]==8 && !q[1])
    bits|=256;
  q[0]=0x8000000000000000;
  if (IBBack(&q[1],1,-1)==14 && !q[0] &&
      IBBack(&q[1],1,-1)==13 && !q[1] && q[2]==8)
    bits|=512;
  "Bit arguments %X nested %d DONE\n",bits,r;
}

IBTest;
