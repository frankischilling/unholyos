// Integer destinations in Terry A. Davis's Compiler/BackFB.HC::ICFOpEqu.
I64 *mx_slot,mx_calls;

F64 MXChange(I64 **p,I64 *q)
{
  mx_calls++;
  *p=q;
  return 2.5;
}

I64 MXAdd(I64 *q)
{
  return *mx_slot+=MXChange(&mx_slot,q);
}

I64 MXSub(I64 reg **p,I64 *q)
{
  return **p-=MXChange(p,q);
}

U0 MXMul(I64 reg **p,I64 *q)
{
  *p[1]*=MXChange(&p[1],q);
}

U0 MXDiv(I64 reg **p,I64 reg i,I64 *q)
{
  *p[i]/=MXChange(&p[i],q);
}

I64 MXLocal(I64 noreg *p,I64 *q)
{
  return *p+=MXChange(&p,q)*2.0;
}

U0 MXFrame(I64 noreg **p,I64 *q)
{
  **p+=MXChange(p,q);
}

U0 MXIndex(I64 reg **p,I64 *q)
{
  (*p)[1]-=MXChange(p,q);
}

I64 MXIndirect(I64 reg **p,I64 *q)
{
  F64 noreg (*fn)(I64 **p,I64 *q);
  fn=&MXChange;
  return **p*=fn(p,q);
}

I64 MXByte(U8 reg **p,U8 *q)
{
  return **p+=MXChange(p,q);
}

I64 MXWord(I16 reg **p,I16 *q)
{
  return **p/=MXChange(p,q);
}

I64 MXSet(I64 reg **p,I64 *q)
{
  return **p=MXChange(p,q);
}

I64 MXMod(I64 reg **p,I64 *q)
{
  return **p%=MXChange(p,q);
}

F64 MXFloatMod(F64 reg **p,F64 *q)
{
  return **p%=MXChange(p,q);
}

I64 MXByteAdd(U8 reg *p)
{
  return *p+=2.5;
}

I64 MXByteSet(U8 reg *p,F64 noreg v)
{
  return *p=v;
}

I64 MXByteSub(I8 reg *p)
{
  return *p-=2.5;
}

I64 MXByteMul(I8 reg **p,F64 reg v)
{
  return **p*=v;
}

U0 MixedPointerProbe()
{
  I64 noreg x[2],y[2],*p[2];
  F64 noreg a=6,b=24,*r=&a;
  I64 n=0;
  mx_calls=0;
  x[0]=6;y[0]=20;mx_slot=x;
  if (MXAdd(y)==22 && x[0]==6 && y[0]==22) n|=1;
  x[0]=6;y[0]=20;p[0]=x;
  if (MXSub(p,y)==17 && x[0]==6 && y[0]==17) n|=2;
  x[0]=6;y[0]=20;p[1]=x;
  MXMul(p,y);
  if (x[0]==6 && y[0]==50) n|=4;
  x[0]=6;y[0]=20;p[1]=x;
  MXDiv(p,1,y);
  if (x[0]==6 && y[0]==8) n|=8;
  x[0]=6;y[0]=20;
  if (MXLocal(x,y)==25 && x[0]==6 && y[0]==25) n|=16;
  x[0]=6;y[0]=20;p[0]=x;
  MXFrame(p,y);
  if (x[0]==8 && y[0]==20) n|=32;
  x[1]=6;y[1]=20;p[0]=x;
  MXIndex(p,y);
  if (x[1]==3 && y[1]==20) n|=64;
  x[0]=6;y[0]=20;p[0]=x;
  if (MXIndirect(p,y)==50 && x[0]==6 && y[0]==50) n|=128;
  x[0]=6;y[0]=0x12FE;p[0]=x;
  if (MXByte(p,y)==256 && x[0]==6 && y[0]==0x1200) n|=256;
  x[0]=6;y[0]=-20;p[0]=x;
  if (MXWord(p,y)==-8 && x[0]==6 && y[0]==-8) n|=512;
  x[0]=6;y[0]=20;p[0]=x;
  if (MXSet(p,y)==2 && x[0]==6 && y[0]==2) n|=1024;
  x[0]=6;y[0]=24;p[0]=x;
  if (MXMod(p,y)==1 && x[0]==6 && y[0]==1) n|=2048;
  if (MXFloatMod(&r,&b)==1.5 && a==6 && b==1.5) n|=4096;
  if (mx_calls==13) n|=8192;
  x[0]=0x12FE;
  if (MXByteAdd(x)==256 && x[0]==0x1200) n|=16384;
  if (MXByteSet(x,259.5)==259 && x[0]==0x1203) n|=32768;
  x[0]=0x1280;
  if (MXByteSub(x)==-130 && x[0]==0x127E) n|=65536;
  x[0]=0x1240;p[0]=x;
  if (MXByteMul(p,2.5)==160 && x[0]==0x12A0) n|=131072;
  mx_slot=NULL;
  "Mixed pointer %X DONE\n",n;
}

MixedPointerProbe;
