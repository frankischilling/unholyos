// A direct call can change OptPass6's live R9 slot. An indirect call saves it.
I64 IUMark(I64 noreg x)
{
  return x;
}

I64 IUClobber(I64 noreg x,I64 noreg y)
{
  asm { MOV R9,U64 &y[RBP] }
  return x;
}

I64 IULength(U8 noreg *s,I64 noreg n)
{
  return IUMark(32)+StrLen(IUClobber(s,n));
}

I64 IUIndirect(U8 noreg *s,I64 noreg n)
{
  I64 noreg (*fn)(I64 a,I64 b);
  fn=&IUClobber;
  return IUMark(32)+StrLen((*fn)(s,n));
}

I64 IUNested(U8 noreg *s,I64 noreg n)
{
  return IUMark(32)+(IUMark(16)+StrLen(IUClobber(s,n)));
}

I64 IURead8(I64 noreg p,I64 noreg n)
{
  return IUMark(32)+InU8(IUClobber(p,n));
}

I64 IURead16(I64 noreg p,I64 noreg n)
{
  return IUMark(32)+InU16(IUClobber(p,n));
}

I64 IURead32(I64 noreg p,I64 noreg n)
{
  return IUMark(32)+InU32(IUClobber(p,n));
}

I64 IUScratch(U8 noreg *s)
{
  I64 noreg len;
  I64 noreg lo;
  I64 noreg hi;
  asm {
    MOV RBX,0x1357
    MOV RCX,0x2468
  }
  len=StrLen(s);
  asm {
    MOV U64 &lo[RBP],RBX
    MOV U64 &hi[RBP],RCX
  }
  return len==3 && lo==0x1300 && hi==0x2468;
}

U0 IUTest()
{
  I64 n=0;
  if (IULength("abc",7)==10 && IULength("",0)==0) n|=1;
  if (IUIndirect("abc",7)==35) n|=2;
  if (IUNested("abc",7)==26) n|=4;
  // Compare against a second read so the value of the POST port can vary by VM.
  if (IURead8(0x80,7)==InU8(0x80)+7) n|=8;
  if (IURead16(0x80,7)==InU16(0x80)+7) n|=16;
  if (IURead32(0x80,7)==InU32(0x80)+7) n|=32;
  if (IUScratch("abc")) n|=64;
  "Unary inputs %X DONE\n",n;
}

IUTest;
