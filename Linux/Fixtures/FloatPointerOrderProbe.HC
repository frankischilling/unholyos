// Folded pointer operands in Terry A. Davis's Compiler/BackFB.HC.
F64 *fp_slot;
I64 fp_calls;

F64 FPChange(F64 **slot,F64 *next)
{
  fp_calls++;
  *slot=next;
  return 2.5;
}

F64 FPSet(F64 *q)
{
  return *fp_slot=FPChange(&fp_slot,q);
}

F64 FPAdd(F64 *q)
{
  return *fp_slot+=FPChange(&fp_slot,q);
}

U0 FPSub(F64 reg **p,F64 *q)
{
  **p-=FPChange(p,q);
}

U0 FPMul(F64 reg **p,F64 *q)
{
  *p[1]*=FPChange(&p[1],q);
}

U0 FPDiv(F64 reg **p,I64 reg i,F64 *q)
{
  *p[i]/=FPChange(&p[i],q);
}

U0 FPFrame(F64 noreg **p,F64 *q)
{
  **p+=FPChange(p,q);
}

U0 FPIndex(F64 reg **p,F64 *q)
{
  (*p)[1]-=FPChange(p,q);
}

F64 FPExpr(F64 reg **p,F64 *q)
{
  return **p=FPChange(p,q)+1.0;
}

U0 FPChain(F64 reg **p,F64 *q)
{
  **p+=FPChange(p,q)*2.0+1.0;
}

U0 FPIndirect(F64 *q)
{
  F64 noreg (*fn)(F64 **slot,F64 *next);
  fn=&FPChange;
  *fp_slot/=fn(&fp_slot,q);
}

F64 FPLocal(F64 noreg *p,F64 *q)
{
  return *p*=FPChange(&p,q);
}

I64 FPReturn(F64 reg **p)
{
  SetRAX(43);
  **p*=2.5;
  return GetRAX;
}

F64 FPPre(F64 reg **p)
{
  return ++(*p[1]);
}

F64 FPAdvance(F64 reg **p)
{
  return ++*p[1];
}

F64 FPPost(F64 reg **p,I64 reg i)
{
  return (*p[i])--;
}

I64 FPIntChange(F64 **p,F64 *next)
{
  fp_calls++;
  *p=next;
  return -7;
}

U0 FPConvert(F64 reg **p,F64 *next)
{
  **p=FPIntChange(p,next);
}

F64 FPGlobalPost()
{
  return (*fp_slot)++;
}

U0 FloatPointerOrderProbe()
{
  F64 noreg x[2],y[2],*p[2];
  I64 n=0;
  fp_calls=0;
  x[0]=5;y[0]=20;fp_slot=x;
  if (FPSet(y)==2.5 && x[0]==5 && y[0]==2.5) n|=1;
  x[0]=5;y[0]=20;fp_slot=x;
  if (FPAdd(y)==2.5 && x[0]==5 && y[0]==22.5) n|=2;
  x[0]=5;y[0]=20;p[0]=x;
  FPSub(p,y);
  if (x[0]==5 && y[0]==17.5) n|=4;
  x[0]=5;y[0]=20;p[1]=x;
  FPMul(p,y);
  if (x[0]==5 && y[0]==50) n|=8;
  x[0]=5;y[0]=20;p[1]=x;
  FPDiv(p,1,y);
  if (x[0]==5 && y[0]==8) n|=16;
  x[0]=5;y[0]=20;p[0]=x;
  FPFrame(p,y);
  if (x[0]==7.5 && y[0]==20) n|=32;
  x[1]=5;y[1]=20;p[0]=x;
  FPIndex(p,y);
  if (x[1]==2.5 && y[1]==20) n|=64;
  x[0]=5;y[0]=20;p[0]=x;
  if (FPExpr(p,y)==3.5 && x[0]==5 && y[0]==3.5) n|=128;
  x[0]=5;y[0]=20;p[0]=x;
  FPChain(p,y);
  if (x[0]==5 && y[0]==26) n|=256;
  x[0]=5;y[0]=20;fp_slot=x;
  FPIndirect(y);
  if (x[0]==5 && y[0]==8) n|=512;
  x[0]=5;y[0]=20;
  if (FPLocal(x,y)==2.5 && x[0]==5 && y[0]==50) n|=1024;
  x[0]=5;p[0]=x;
  if (FPReturn(p)==43 && x[0]==12.5) n|=2048;
  x[0]=5;x[1]=13;p[1]=x;
  if (FPPre(p)==6 && x[0]==6 && p[1]==x &&
      FPAdvance(p)==13 && p[1]==x+1 && x[1]==13) n|=4096;
  x[0]=5;p[1]=x;
  if (FPPost(p,1)==5 && x[0]==4) n|=8192;
  x[0]=5;y[0]=20;p[0]=x;
  FPConvert(p,y);
  if (x[0]==5 && y[0]==-7) n|=16384;
  x[0]=5;fp_slot=x;
  if (FPGlobalPost==5 && x[0]==6) n|=32768;
  if (fp_calls==12) n|=65536;
  fp_slot=NULL;
  "Float pointer order %X DONE\n",n;
}

FloatPointerOrderProbe;
