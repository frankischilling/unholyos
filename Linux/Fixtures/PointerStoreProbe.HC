// Terry A. Davis's Compiler/OptPass6.HC trusts the direct callee's
// register mask. An indirect call saves the live pointer in R9.
I64 *APPtr(I64 noreg *p)
{
  return p;
}

I64 APValue(I64 noreg a)
{
  return a;
}

I64 APClobber(I64 noreg a,I64 noreg *q)
{
  asm { MOV R9,U64 &q[RBP] }
  return a;
}

I64 APSet(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)=APClobber(42,q);
}

U0 APStore(I64 noreg *p,I64 noreg *q)
{
  *APPtr(p)=APClobber(42,q);
}

I64 APAdd(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)+=APClobber(42,q);
}

I64 APDiv(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)/=APClobber(3,q);
}

I64 APOuter(I64 noreg *p,I64 noreg *q)
{
  return APValue(100)+(*p=APClobber(42,q));
}

I64 APSimple(I64 noreg *p,I64 noreg a)
{
  return *APPtr(p)=APValue(a);
}

I64 APLocal(I64 noreg *p,I64 noreg a)
{
  return *p=APValue(a);
}

I64 APReg(I64 reg *p,I64 noreg a)
{
  return *p=APValue(a);
}

I64 APImm(I64 noreg *p)
{
  return *APPtr(p)=42;
}

U8 *APBytePtr(I64 noreg *p)
{
  return p;
}

I64 APMul(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)*=APClobber(3,q);
}

I64 APShl(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)<<=APClobber(2,q);
}

I64 APRem(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)%=APClobber(4,q);
}

I64 APXor(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)^=APClobber(42,q);
}

U0 APAddUnused(I64 noreg *p,I64 noreg *q)
{
  *APPtr(p)+=APClobber(42,q);
}

I64 APLate(I64 noreg *p,I64 noreg *q)
{
  return *p+=APClobber(42,q);
}

I64 APIndirect(I64 noreg *p,I64 noreg *q)
{
  I64 noreg (*fn)(I64 a,I64 *b);
  fn=&APClobber;
  return *APPtr(p)=(*fn)(42,q);
}

I64 APByte(I64 noreg *p,I64 noreg *q)
{
  return *APBytePtr(p)=APClobber(300,q);
}

I64 APByteAdd(I64 noreg *p,I64 noreg *q)
{
  return *APBytePtr(p)+=APClobber(300,q);
}

I64 APOff(I64 noreg *p,I64 noreg *q)
{
  return APPtr(p)[1]=APClobber(42,q);
}

I64 APDeep(I64 noreg *p,I64 noreg *q)
{
  return APValue(100)+(*APPtr(p)=APClobber(42,q));
}

I64 APSub(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)-=APClobber(6,q);
}

I64 APAnd(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)&=APClobber(5,q);
}

I64 APOr(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)|=APClobber(10,q);
}

I64 APShr(I64 noreg *p,I64 noreg *q)
{
  return *APPtr(p)>>=APClobber(2,q);
}

I64 APRedirect(I64 **p,I64 *q)
{
  *p=q;
  return 17;
}

I64 APReread(I64 noreg *p,I64 noreg *q)
{
  return *p=APRedirect(&p,q);
}

U0 APTest()
{
  I64 noreg x[2],y,addr=&y,n=0;
  x[0]=6;x[1]=7;y=9;
  if (APSet(x,&y)==42 && x[0]==6 && y==42) n|=1;
  y=9;
  APStore(x,&y);
  if (x[0]==6 && y==42) n|=2;
  y=9;
  if (APAdd(x,&y)==51 && y==51 && APSub(x,&y)==45 && y==45) n|=4;
  if (APDiv(x,&y)==15 && y==15 && APMul(x,&y)==45 && y==45 &&
      APRem(x,&y)==1 && y==1) n|=8;
  if (APShl(x,&y)==4 && y==4 && APShr(x,&y)==1 && y==1) n|=16;
  if (APOr(x,&y)==11 && APXor(x,&y)==33 && APAnd(x,&y)==1 && y==1) n|=32;
  APAddUnused(x,&y);
  if (x[0]==6 && y==43) n|=64;
  if (APOff(x,&y)==42 && x[1]==7 && y==42) n|=128;
  y=0x1209;
  if (APByte(x,&y)==300 && y==0x122C &&
      APByteAdd(x,&y)==344 && y==0x1258) n|=256;
  y=9;
  if (APIndirect(x,&y)==42 && x[0]==42 && y==9) n|=512;
  x[0]=6;
  if (APDeep(x,&y)==addr+42 && x[0]==42 && y==9) n|=1024;
  x[0]=6;
  if (APOuter(x,&y)==addr+42 && x[0]==42 && y==9) n|=2048;
  if (APLate(x,&y)==84 && x[0]==84 && y==9) n|=4096;
  if (APSimple(x,12)==12 && x[0]==12 && APLocal(x,13)==13 && x[0]==13 &&
      APReg(x,14)==14 && x[0]==14 && APImm(x)==42 && x[0]==42) n|=8192;
  if (APReread(x,&y)==17 && x[0]==42 && y==17) n|=16384;
  "Pointer stores %X DONE\n",n;
}

APTest;

I64 APPost(U8 noreg *p)
{
  return *p++=APValue(300);
}

I64 APBack(I8 noreg *p)
{
  return *p--=APValue(255);
}

I64 APRegByte(U8 reg *p)
{
  return *p++=APValue(300);
}

I64 APWord(I64 noreg *p)
{
  return *p++=APValue(42);
}

I64 APRegWord(I64 reg *p)
{
  return *p--=APValue(42);
}

I64 APShort(I16 noreg *p)
{
  return *p--=APValue(65535);
}

I64 APTwice(I64 noreg **p)
{
  return *(*p)++=APValue(42);
}

I64 APTwiceByte(U8 noreg **p)
{
  return *(*p)--=APValue(300);
}

I64 APPostArg(U8 noreg *p,I64 noreg a)
{
  return *p++=a;
}

I64 APPostImm(U8 noreg *p)
{
  return *p++=42;
}

U0 APPostLoop(U8 reg *p)
{
  *p++=42;
}

U0 APPostScaled(I64 noreg *p)
{
  *p++=42;
}

U0 APPostFrom(I64 reg *p,I64 noreg a)
{
  *p++=a;
}

U0 APPostTest()
{
  I64 noreg words[3],*p=words,n=0;
  U8 noreg bytes[3],*q=bytes+2;
  I16 noreg short_val=0;
  words[1]=22;
  if (APPost(bytes)==300 && bytes[0]==44 && APBack(bytes+1)==255 && bytes[1]==255) n|=1;
  if (APRegByte(bytes+2)==300 && bytes[2]==44) n|=2;
  if (APWord(words)==42 && words[0]==42 && APRegWord(words+2)==42 &&
      words[2]==42 && words[1]==22) n|=4;
  if (APShort(&short_val)==65535 && short_val==-1) n|=8;
  if (APTwice(&p)==42 && p==words+1 && APTwice(&p)==42 &&
      p==words+2 && words[1]==42) n|=16;
  bytes[2]=0;
  if (APTwiceByte(&q)==300 && q==bytes+1 && bytes[2]==44) n|=32;
  if (APPostArg(bytes,257)==257 && bytes[0]==1 &&
      APPostImm(bytes+1)==42 && bytes[1]==42) n|=64;
  APPostLoop(bytes+2);
  APPostScaled(words+1);
  APPostFrom(words,1234);
  if (bytes[2]==42 && words[1]==42 && words[0]==1234) n|=128;
  "Post stores %X DONE\n",n;
}

APPostTest;
