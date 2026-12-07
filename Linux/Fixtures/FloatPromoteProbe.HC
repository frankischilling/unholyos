I64 PromoteEcho(I64 x) {return x;}
I64 PromoteRet(I64 x) {return x+0.0;}
I64 PromoteArg(I64 x) {return PromoteEcho(0.0+x);}
I64 PromoteCast(I64 x) {return (x-0.0)(I64);}
I64 PromoteToI64(I64 x) {return ToI64(x+0.0);}
I64 PromoteMulOne(I64 x) {return ToI64(x*1.0);}
I64 PromoteNegZero(I64 x) {return ToI64(x+0x8000000000000000(F64));}
I64 PromoteCancelRet(I64 x) {return x+1.0-1.0;}
I64 PromoteCancelCall(I64 x) {return ToI64(x+1.0-1.0);}
I64 PromoteSubtract(I64 x) {return ToI64((x+0.0)-9007199254740992.0);}
I64 PromoteUnsigned(U64 x) {return x+0.0;}
I64 PromoteNarrow(I8 x) {return ToI64(x+0.0);}
I64 PromoteSign(I64 x) {return SignI64(x+0.0);}
I64 PromoteCallSign(I64 x) {return SignI64(PromoteEcho(x)+0.0);}

Bool PromoteBranch(I64 x)
{
  if (9007199254740992.0<x+0.0) return TRUE;
  return FALSE;
}

I64 PromoteStore(I64 noreg x)
{
  I64 y=x+0.0;
  return y;
}

I64 PromoteStoreCall(I64 x)
{
  I64 y=PromoteEcho(x)+0.0;
  return y;
}

I64 PromoteStoreProduct(I64 x)
{
  I64 y=(x*3)+0.0;
  return y;
}

I64 PromoteStoreNarrow(I32 x)
{
  I64 y=x+0.0;
  return y;
}

I64 PromoteIndirect(I64 *x,I64 *y)
{
  *y=*x+0.0;
  return *y;
}

I64 promote_calls=0;
I64 PromoteCount(I64 x)
{
  promote_calls++;
  return x;
}

I64 *PromoteAddress(I64 *p)
{
  promote_calls++;
  return p;
}

I64 PromoteLoadCall(I64 *p) {I64 y=*PromoteAddress(p)+0.0;return y;}
I64 PromoteLoadPost(I64 *p) {I64 y=*(p++)+0.0;return y;}
I64 PromoteLoadPre(I64 *p) {I64 y=*(++p)+0.0;return y;}
I64 PromoteLoadIndexed(I64 *p,I64 i) {I64 y=p[i]+0.0;return y;}
I64 PromoteLoadScaled(I64 *p,I64 i) {I64 y=p[i*3]+0.0;return y;}
I64 PromoteLoadChain(I64 **p) {I64 y=**p+0.0;return y;}
I64 PromoteAndLoad(I64 x) {I64 y=-1;y&=x+0.0;return y;}
I64 PromoteAndCall(I64 x) {I64 y=-1;y&=PromoteEcho(x)+0.0;return y;}
I64 PromoteAddLoad(I64 x) {I64 y=2;y+=x+0.0;return y;}

I64 PromotePtrNoReg(I64 noreg *p) {I64 y=*p+0.0;return y;}
I64 PromoteBaseNoReg(I64 noreg *p,I64 i) {I64 y=p[i]+0.0;return y;}
I64 PromoteIndexNoReg(I64 *p,I64 noreg i) {I64 y=p[i]+0.0;return y;}
I64 PromoteIndexNarrow(I64 *p,I32 i) {I64 y=p[i]+0.0;return y;}
I64 PromoteOffset(I64 *p) {I64 y=p[-1]+0.0;return y;}
I64 PromoteOffsetNoReg(I64 noreg *p) {I64 y=p[-1]+0.0;return y;}
I64 PromoteFrameAddress(I64 x) {I64 y=*(&x)+0.0;return y;}

U0 FloatPromoteRun()
{
  I64 x=0x20000000000001,q=0x4008000000000000,r=0x43D0020000000000,y,*p=&q;
  U64 res=0;
  if (PromoteRet(x)==0x4340000000000000) res|=1;
  if (PromoteArg(x)==0x4340000000000000) res|=2;
  if (PromoteCast(x)==0x4340000000000000) res|=4;
  if (PromoteToI64(x)==x && PromoteMulOne(x)==x) res|=8;
  if (PromoteNegZero(x)==x-1) res|=0x10;
  if (PromoteCancelRet(x)==x && PromoteCancelCall(x)==x-1) res|=0x20;
  if (PromoteSubtract(x)==1 && PromoteBranch(x)) res|=0x40;
  "FP promote contexts %X\n",res;

  res=0;
  if (PromoteStore(q)==3 && PromoteStore(x)==0) res|=1;
  if (PromoteStoreCall(x)==0x4340000000000000) res|=2;
  if (PromoteStoreProduct(x)==0x4358000000000001) res|=4;
  if (PromoteIndirect(&q,&y)==3 && y==3) res|=8;
  if (PromoteUnsigned(0xFFFFFFFFFFFFFFFF)==0xBFF0000000000000) res|=0x10;
  if (PromoteStoreNarrow(-2)==0x8000000000000000 && PromoteNarrow(-2)==-2)
    res|=0x20;
  if (PromoteSign(x)==0 && PromoteCallSign(x)==1) res|=0x40;
  if (ToI64(PromoteCount(x)+0.0)==x && promote_calls==1) res|=0x80;
  "FP promote producers %X\n",res;

  res=0;
  if (PromoteLoadCall(p)==r && promote_calls==2) res|=1;
  if (PromoteLoadPost(p)==r) res|=2;
  if (PromoteLoadPre(p-1)==r) res|=4;
  if (PromoteLoadIndexed(p,0)==3) res|=8;
  if (PromoteLoadScaled(p,0)==r) res|=0x10;
  if (PromoteLoadChain(&p)==r) res|=0x20;
  if (PromoteAndLoad(3)==0 && PromoteAndCall(3)==q) res|=0x40;
  if (PromoteAddLoad(3)==5) res|=0x80;
  "FP promote consumers %X\n",res;

  res=0;
  if (PromotePtrNoReg(p)==r) res|=1;
  if (PromoteBaseNoReg(p,0)==r) res|=2;
  if (PromoteIndexNoReg(p,0)==r) res|=4;
  if (PromoteIndexNarrow(p,0)==r) res|=8;
  if (PromoteOffset(p+1)==3) res|=0x10;
  if (PromoteOffsetNoReg(p+1)==r) res|=0x20;
  if (PromoteFrameAddress(q)==r) res|=0x40;
  "FP promote addresses %X DONE\n",res;
}

FloatPromoteRun;
