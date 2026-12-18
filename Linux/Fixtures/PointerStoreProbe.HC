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

U0 APExpressions()
{
  I64 noreg x,y,r,n=0;
  I64 noreg (*fn)(I64 a,I64 *b);
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)+1;
  if (x==2 && y==37 && r==y) n|=1;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)*3;
  if (x==2 && y==48 && r==y) n|=2;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)/3;
  if (x==2 && y==32 && r==y) n|=4;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)+APValue(2);
  if (x==2 && y==38 && r==y) n|=8;
  x=2;y=30;r=*APPtr(&x)+=APValue(2)+APClobber(6,&y);
  if (x==2 && y==38 && r==y) n|=16;
  x=2;y=30;r=*APPtr(&x)+=-APClobber(6,&y);
  if (x==2 && y==24 && r==y) n|=32;
  x=2;y=30;r=*APPtr(&x)+=MaxI64(APClobber(6,&y),3);
  if (x==2 && y==36 && r==y) n|=64;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)<<2;
  if (x==2 && y==54 && r==y) n|=128;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)==6;
  if (x==2 && y==31 && r==y) n|=256;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)^0xFFFFFFFF00000000;
  if (x==2 && y==-4294967260 && r==y) n|=512;
  x=2;y=30;r=*APPtr(&x)+=APClobber(6,&y)%5;
  if (x==2 && y==31 && r==y) n|=1024;
  x=2;y=30;r=*APPtr(&x)=APClobber(6,&y)+1;
  if (x==2 && y==7 && r==7) n|=2048;
  x=2;y=30;*APPtr(&x)*=APClobber(6,&y)-1;
  if (x==2 && y==150) n|=4096;
  fn=&APClobber;
  x=2;y=30;r=*APPtr(&x)+=(*fn)(6,&y)+APValue(2);
  if (x==10 && y==30 && r==10) n|=8192;
  x=2;y=30;r=*APBytePtr(&x)=APClobber(300,&y)+1;
  if (x==2 && y==45 && r==301) n|=16384;
  "Expression stores %X DONE\n",n;
}

APExpressions;

I64 APRChange(I64 **dst,I64 *p)
{
  *dst=p;
  return 3;
}

I64 APRedirectAdd(I64 noreg *p,I64 noreg *q)
{
  return *p+=APRChange(&p,q)+1;
}

I64 APRedirectSub(I64 noreg *p,I64 noreg *q)
{
  return *p-=APRChange(&p,q)*2;
}

I64 APRedirectSet(I64 noreg *p,I64 noreg *q)
{
  return *p=APRChange(&p,q)<<2;
}

I64 APRedirectMul(I64 noreg *p,I64 noreg *q)
{
  return *p*=APRChange(&p,q);
}

I64 APRedirectDiv(I64 noreg *p,I64 noreg *q)
{
  return *p/=APRChange(&p,q)+1;
}

I64 APRedirectShift(I64 noreg *p,I64 noreg *q)
{
  return *p<<=APRChange(&p,q)-1;
}

I64 APRedirectXor(I64 noreg *p,I64 noreg *q)
{
  return *p^=APRChange(&p,q)|4;
}

I64 APRedirectMod(I64 noreg *p,I64 noreg *q)
{
  return *p%=APRChange(&p,q)+2;
}

I64 APRedirectRight(I64 noreg *p,I64 noreg *q)
{
  return *p+=APValue(5)+APRChange(&p,q);
}

I64 APRedirectLeft(I64 noreg *p,I64 noreg *q)
{
  return *p+=APRChange(&p,q)+APValue(5);
}

I64 APIndexedUpdate(I64 noreg *p,I64 noreg *q)
{
  return p[1]+=APRChange(&p,q)+1;
}

I64 APIndexedStore(I64 noreg *p,I64 noreg *q)
{
  return p[1]=APRChange(&p,q)+1;
}

I64 APInlineChange(I64 noreg *p,I64 noreg *q)
{
  return *p+=((*(&p)=q)==q)+2;
}

U0 APRCases()
{
  I64 a,b,n=0,x[2],y[2];
  a=7;b=32;
  if (APRedirectAdd(&a,&b)==36 && a==7 && b==36) n|=1;
  a=7;b=32;
  if (APRedirectSub(&a,&b)==26 && a==7 && b==26) n|=2;
  a=7;b=32;
  if (APRedirectSet(&a,&b)==12 && a==7 && b==12) n|=4;
  a=7;b=32;
  if (APRedirectMul(&a,&b)==96 && a==7 && b==96) n|=8;
  a=7;b=32;
  if (APRedirectDiv(&a,&b)==8 && a==7 && b==8) n|=16;
  a=7;b=32;
  if (APRedirectShift(&a,&b)==128 && a==7 && b==128) n|=32;
  a=7;b=32;
  if (APRedirectXor(&a,&b)==39 && a==7 && b==39) n|=64;
  a=7;b=32;
  if (APRedirectMod(&a,&b)==2 && a==7 && b==2) n|=128;
  a=7;b=32;
  if (APRedirectRight(&a,&b)==40 && a==7 && b==40) n|=256;
  a=7;b=32;
  if (APRedirectLeft(&a,&b)==40 && a==7 && b==40) n|=512;
  x[1]=7;y[1]=32;
  if (APIndexedUpdate(x,y)==11 && x[1]==11 && y[1]==32) n|=1024;
  if (APIndexedStore(x,y)==4 && x[1]==4 && y[1]==32) n|=2048;
  a=7;b=32;
  if (APInlineChange(&a,&b)==35 && a==7 && b==35) n|=4096;
  "Redirect stores %X DONE\n",n;
}

APRCases;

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
