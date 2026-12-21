// Compiler/OptPass4.HC and BackC.HC by Terry A. Davis.
I64 *po_global,po_visits;

I64 POChange(I64 **slot,I64 *next)
{
  po_visits++;
  *slot=next;
  return 3;
}

I64 POSet(I64 *q)
{
  return *po_global=POChange(&po_global,q);
}

I64 POAdd(I64 *q)
{
  return *po_global+=POChange(&po_global,q)+1;
}

I64 POIndex(I64 *q)
{
  return po_global[1]=POChange(&po_global,q);
}

I64 POReg(I64 reg **p,I64 *q)
{
  return **p=POChange(p,q);
}

I64 POFrame(I64 noreg **p,I64 *q)
{
  return **p=POChange(p,q);
}

I64 POField(I64 reg **p,I64 *q)
{
  return *p[1]*=POChange(p+1,q);
}

I64 POEntry(I64 noreg **p,I64 *q)
{
  return *p[1]*=POChange(p+1,q);
}

I64 POShift(I64 reg **p,I64 *q)
{
  return **p<<=POChange(p,q);
}

I64 PODiv(I64 reg **p,I64 *q)
{
  return **p/=POChange(p,q);
}

I64 POExpr(I64 noreg *p,I64 *q)
{
  return *p=POChange(&p,q)*2;
}

I64 POScaled(I64 reg **p,I64 reg i,I64 *q)
{
  return *p[i]-=POChange(&p[i],q);
}

I64 POIndirect(I64 *q)
{
  I64 noreg (*fn)(I64 **slot,I64 *next);
  fn=&POChange;
  return *po_global%=fn(&po_global,q)+2;
}

U0 POUnused(I64 reg **p,I64 *q)
{
  **p^=POChange(p,q);
}

I64 POByte(U8 reg **p,U8 *q)
{
  return **p=POChange(p,q)+256;
}

I64 PONext(I64 reg **p,I64 *q)
{
  return (*p)[1]+=POChange(p,q);
}

I64 POOr(I64 *q)
{
  return *po_global|=POChange(&po_global,q)<<1;
}

U0 PointerOrderProbe()
{
  I64 noreg x[2],y[2],*p[2],n=0;
  U8 noreg *byte_ptr;
  po_visits=0;
  x[0]=12;y[0]=48;po_global=x;
  if (POSet(y)==3 && x[0]==12 && y[0]==3) n|=1;
  x[0]=12;y[0]=48;po_global=x;
  if (POAdd(y)==52 && x[0]==12 && y[0]==52) n|=2;
  x[1]=12;y[1]=48;po_global=x;
  if (POIndex(y)==3 && x[1]==3 && y[1]==48) n|=4;
  x[0]=12;y[0]=48;p[0]=x;
  if (POReg(p,y)==3 && x[0]==12 && y[0]==3) n|=8;
  x[0]=12;y[0]=48;p[0]=x;
  if (POFrame(p,y)==3 && x[0]==3 && y[0]==48) n|=16;
  x[0]=12;y[0]=48;p[1]=x;
  if (POField(p,y)==144 && x[0]==12 && y[0]==144) n|=32;
  x[0]=12;y[0]=48;p[1]=x;
  if (POEntry(p,y)==36 && x[0]==36 && y[0]==48) n|=64;
  x[0]=12;y[0]=48;p[0]=x;
  if (POShift(p,y)==384 && x[0]==12 && y[0]==384) n|=128;
  x[0]=12;y[0]=48;p[0]=x;
  if (PODiv(p,y)==16 && x[0]==12 && y[0]==16) n|=256;
  x[0]=12;y[0]=48;
  if (POExpr(x,y)==6 && x[0]==12 && y[0]==6) n|=512;
  x[0]=12;y[0]=48;p[1]=x;
  if (POScaled(p,1,y)==45 && x[0]==12 && y[0]==45) n|=1024;
  x[0]=12;y[0]=48;po_global=x;
  if (POIndirect(y)==3 && x[0]==12 && y[0]==3) n|=2048;
  x[0]=12;y[0]=48;p[0]=x;
  POUnused(p,y);
  if (x[0]==12 && y[0]==51) n|=4096;
  x[0]=12;y[0]=0x1234;byte_ptr=x;
  if (POByte(&byte_ptr,y)==259 && x[0]==12 && y[0]==0x1203) n|=8192;
  x[1]=12;y[1]=48;p[0]=x;
  if (PONext(p,y)==15 && x[1]==15 && y[1]==48) n|=16384;
  x[0]=12;y[0]=48;po_global=x;
  if (POOr(y)==54 && x[0]==12 && y[0]==54) n|=32768;
  if (po_visits==16) n|=65536;
  po_global=NULL;
  "Pointer order %X DONE\n",n;
}

PointerOrderProbe;
