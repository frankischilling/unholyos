// A direct HolyC call can write the first expression slot in R9.
I64 LGMark(I64 noreg x)
{
  return x;
}

I64 LGClobber(I64 noreg x,I64 noreg y)
{
  asm { MOV R9,U64 &y[RBP] }
  return x;
}

I64 LGAnd(I64 noreg a,I64 noreg b)
{
  return LGMark(a)&&LGClobber(b,1);
}

I64 LGOr(I64 noreg a,I64 noreg b)
{
  return LGMark(a)||LGClobber(b,1);
}

I64 LGXor(I64 noreg a,I64 noreg b)
{
  return LGMark(a)^^LGClobber(b,1);
}

I64 LGMAnd(I64 noreg a,I64 noreg b)
{
  return a&&b;
}

I64 LGMOr(I64 noreg a,I64 noreg b)
{
  return a||b;
}

I64 LGMXor(I64 noreg a,I64 noreg b)
{
  return a^^b;
}

I64 LGRAnd(I64 reg a,I64 reg b)
{
  return a&&b;
}

I64 LGROr(I64 reg a,I64 reg b)
{
  return a||b;
}

I64 LGRXor(I64 reg a,I64 reg b)
{
  return a^^b;
}

I64 LGNot(U8 noreg a)
{
  return !a;
}

I64 LGLate(I64 noreg a,I64 noreg b)
{
  return a&&(a=b);
}

I64 LGOuter(I64 noreg a,I64 noreg b)
{
  return LGMark(32)+(LGMark(a)&&LGClobber(b,1));
}

I64 LGIndirect(I64 noreg a,I64 noreg b)
{
  I64 noreg (*fn)(I64 x,I64 y);
  fn=&LGClobber;
  return LGMark(a)&&(*fn)(b,1);
}

I64 LGRegLate(I64 reg a,I64 noreg b)
{
  return a||(a=b);
}

I64 LGScratch(I64 noreg a,I64 noreg b)
{
  I64 noreg c;
  I64 noreg d;
  I64 noreg e;
  I64 noreg f;
  c=a^^b;
  asm {
    MOV U64 &d[RBP],RBX
    MOV U64 &e[RBP],RCX
    MOV U64 &f[RBP],RDX
  }
  return c==0 && d==1 && e==b && f==a;
}

I64 LGBranch(I64 noreg a,I64 noreg b)
{
  if (a&&(a=b))
    return -1;
  return a;
}

U0 LGTest()
{
  I64 n=0,i,j;
  if (LGAnd(0,1)==1 && LGAnd(1,0)==0) n|=1;
  if (LGOr(0,0)==1) n|=2;
  if (LGXor(0,1)==0 && LGXor(0,0)==1) n|=4;
  if (LGIndirect(0,1)==0 && LGIndirect(1,1)==1) n|=8;
  if (LGOuter(1,1)==2 && LGOuter(0,1)==1) n|=16;
  if (LGLate(0,1)==1 && LGRegLate(1,0)==0) n|=32;
  if (LGScratch(11,13)) n|=64;
  if (LGNot(0)==1 && !LGNot(0x80)) n|=128;
  if (LGBranch(0,1)==0 && LGBranch(3,1)==-1) n|=256;
  for (i=-1;i<=1;i++)
    for (j=-1;j<=1;j++) {
      if (LGMAnd(i,j)!=!!i*!!j || LGRAnd(i,j)!=LGMAnd(i,j)) n=-1;
      if (LGMOr(i,j)!=!!(i|j) || LGROr(i,j)!=LGMOr(i,j)) n=-1;
      if (LGMXor(i,j)!=(!!i^!!j) || LGRXor(i,j)!=LGMXor(i,j)) n=-1;
    }
  "Logical values %X DONE\n",n;
}

LGTest;
