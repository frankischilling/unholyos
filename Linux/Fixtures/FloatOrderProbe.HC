// Terry A. Davis's Compiler/OptPass012.HC and Compiler/Templates.HC.
// Bits 0..3 report <, <=, > and >= in that order.
#define FO_QNAN 0x7FF8000000000023(F64)
#define FO_SNAN 0xFFF0000000000001(F64)
#define FO_NZERO 0x8000000000000000(F64)
#define FO_INF 0x7FF0000000000000(F64)
#define FO_TINY 0x0000000000000001(F64)

I64 FOValue(F64 x,F64 y)
{
  return (x<y)+2*(x<=y)+4*(x>y)+8*(x>=y);
}

I64 FOBranch(F64 x,F64 y)
{
  I64 r=0;
  if (x<y) r|=1;
  if (x<=y) r|=2;
  if (x>y) r|=4;
  if (x>=y) r|=8;
  return r;
}

I64 FOFoldBranch()
{
  I64 r=0;
  if (FO_QNAN<1.0) r|=1;
  if (FO_QNAN<=1.0) r|=2;
  if (FO_QNAN>1.0) r|=4;
  if (FO_QNAN>=1.0) r|=8;
  return r;
}

I64 FOProduced(F64 x,F64 y)
{
  return (x+1.0<y)+2*(x+1.0<=y)+4*(x+1.0>y)+8*(x+1.0>=y);
}

U0 FloatOrderRun()
{
  I64 a,b,c,d,e,f,g,h;
  a=(FO_QNAN<1.0)+2*(FO_QNAN<=1.0)+4*(FO_QNAN>1.0)+8*(FO_QNAN>=1.0);
  b=(1.0<FO_SNAN)+2*(1.0<=FO_SNAN)+4*(1.0>FO_SNAN)+8*(1.0>=FO_SNAN);
  c=(FO_QNAN<FO_SNAN)+2*(FO_QNAN<=FO_SNAN)+4*(FO_QNAN>FO_SNAN)+8*(FO_QNAN>=FO_SNAN);
  d=(FO_SNAN<1)+2*(FO_SNAN<=1)+4*(FO_SNAN>1)+8*(FO_SNAN>=1);
  e=(0.0<FO_NZERO)+2*(0.0<=FO_NZERO)+4*(0.0>FO_NZERO)+8*(0.0>=FO_NZERO);
  f=(FO_TINY<0.0)+2*(FO_TINY<=0.0)+4*(FO_TINY>0.0)+8*(FO_TINY>=0.0);
  g=(1.0<FO_INF)+2*(1.0<=FO_INF)+4*(1.0>FO_INF)+8*(1.0>=FO_INF);
  h=(FO_QNAN==FO_QNAN)+2*(FO_QNAN!=FO_SNAN)+4*(0.0!=FO_NZERO)+8*(FO_INF==FO_INF);
  "FP order fold %X%X%X%X %X%X%X%X\n",a,b,c,d,e,f,g,h;
  "FP order value %X%X %X%X\n",FOValue(FO_QNAN,1.0),FOValue(1.0,FO_SNAN),
        FOProduced(FO_QNAN,1.0),FOProduced(1.0,FO_SNAN);
  "FP order branch %X %X%X DONE\n",FOFoldBranch,
        FOBranch(FO_QNAN,1.0),FOBranch(1.0,FO_SNAN);
}
FloatOrderRun;
