// Compare indirect results with the by-value stores in Terry A. Davis's
// Compiler/BackC.HC::ICAssign and Compiler/BackA.HC::ICAddSubEctEqu.
U8 *ip_slot;
I64 ip_value,ip_calls;

I64 IPByte(U8 reg *p) {return *p=259;}
I64 IPWord(I16 reg *p,I64 reg v) {return *p=v;}
I64 IPDWord(U32 noreg *p,I64 noreg v) {return *p=v;}
I64 IPDouble(I8 reg **p,I64 reg v) {return **p=v;}
I64 IPGlobal() {return *ip_slot=ip_value;}
I64 IPWide(U8 reg *p) {return *p=0x12345678000000AA;}
I64 IPAdd(U8 reg *p,I64 reg v) {return *p=v+7;}
I64 IPReg(U8 reg *p,I64 reg v) {return *p=v;}
I64 IPSigned(I8 reg *p) {return *p=255;}
I64 IPDisp(U8 reg *p,I64 reg v) {return p[1]=v;}
I64 IPIndex(U8 reg *p,I64 reg i) {return p[i]=259;}
I64 IPFrame(I64 reg v) {U8 noreg x;return x=v;}
I64 IPRead(U8 reg *p,I64 reg *q) {return *p=*q;}
I64 IPReadWord(I16 reg *p,I64 reg *q) {return *p=*q;}
I64 IPReadGlobal(U8 reg *p) {return *p=ip_value;}
I64 IPNested(U8 reg *p,I64 reg v) {return 13+(*p=v);}
I64 IPOr(I8 reg *p) {return *p|=0x10000;}
I64 IPXor(I8 reg *p) {return *p^=0x10000;}
I64 IPAnd(I8 reg *p) {return *p&=0xFFFFFFFF;}
I64 IPOrWord(I8 reg *p) {return *p|=0x100;}
I64 IPXorByte(I8 reg *p) {return *p^=1;}
I64 IPInc(U8 reg *p) {return *p+=1;}
I64 IPIncDisp(U8 reg *p) {return p[1]+=1;}
I64 IPStore(I64 reg v) {SetRAX(71);*ip_slot=v;return GetRAX;}
U8 *IPPtr(U8 *p) {ip_calls++;return p;}
I64 IPCall(U8 *p,I64 reg v) {return *IPPtr(p)=v;}
I64 IPCallRead(U8 *p,I64 reg *q) {return *IPPtr(p)=*q;}
I64 IPCallStack(U8 *p,I64 noreg v) {return *IPPtr(p)=v;}
I64 IPPost(U8 reg *p) {return *p++=ip_value;}
I64 IPQWord(I64 reg *p,I64 reg *q) {return *p=*q;}
I64 IPArray(U8 reg **p,I64 reg i,I64 reg v) {return *p[i]=v;}
I64 IPXorDisp(I8 reg *p) {return p[1]^=0x10000;}

U0 IntegerPointerProbe()
{
  I64 noreg x=0x123400,*q;
  I64 noreg z[2];
  U8 *a[2],*w=z;
  U8 *b=&x,*g=&ip_value;
  I64 n=0;
  q=&x;
  if (IPByte(&x)==259 && x==0x123403) n|=1;
  if (IPWord(&x,0x1FFFF)==0x1FFFF && x==0x12FFFF) n|=2;
  x=0x1200000000;
  if (IPDWord(&x,0x100000003)==0x100000003 && x==0x1200000003) n|=4;
  x=0x1200;
  if (IPDouble(&q,255)==255 && x==0x12FF) n|=8;
  ip_slot=&x;ip_value=259;
  if (IPGlobal==259 && x==0x1203) n|=16;
  if (IPWide(&x)==0x12345678000000AA && x==0x12AA) n|=32;
  if (IPAdd(&x,255)==262 && x==0x1206) n|=64;
  if (IPReg(&x,-1)==-1 && x==0x12FF) n|=128;
  if (IPSigned(&x)==255 && x==0x12FF) n|=256;
  if (IPDisp(&x,259)==3 && x==0x3FF) n|=512;
  if (IPIndex(&x,1)==3 && x==0x3FF) n|=1024;
  if (IPFrame(259)==3) n|=2048;
  x=0x123456;
  if (IPRead(b+1,&x)==0x125656 && x==0x125656) n|=4096;
  x=0x123456;
  if (IPReadWord(b+1,&x)==0x345656 && x==0x345656) n|=8192;
  ip_value=0x123456;
  if (IPReadGlobal(g+1)==0x125656 && ip_value==0x125656) n|=16384;
  x=0x1200;
  if (IPNested(&x,259)==272 && x==0x1203) n|=32768;
  x=0x12FF;
  if (IPOr(&x)==0xFFFFFFFF && x==0x12FF) n|=65536;
  if (IPXor(&x)==0xFFFEFFFF && x==0x12FF) n|=131072;
  if (IPAnd(&x)==0xFFFFFFFF && x==0x12FF) n|=262144;
  if (IPOrWord(&x)==-1 && x==0x12FF) n|=524288;
  if (IPXorByte(&x)==-2 && x==0x12FE) n|=1048576;
  x=0x12FF;
  if (IPInc(&x)==256 && x==0x1200) n|=2097152;
  x=0xFF12;
  if (IPIncDisp(&x)==0 && x==0x12) n|=4194304;
  if (IPStore(259)==71 && x==3) n|=8388608;
  ip_calls=0;
  if (IPCall(&x,515)==515 && x==3) n|=0x1000000;
  x=0x123456;
  if (IPCallRead(b+1,&x)==0x125656 && x==0x125656) n|=0x2000000;
  if (IPCallStack(&x,257)==257 && x==0x125601) n|=0x4000000;
  if (ip_calls==3) n|=0x8000000;
  ip_value=0x123456;
  if (IPPost(g+1)==0x125656 && ip_value==0x125656) n|=0x10000000;
  z[0]=0x123456;z[1]=0;
  if (IPQWord(w+1,z)==0x12345656 && z[0]==0x12345656 && !z[1]) n|=0x20000000;
  a[1]=&x;
  if (IPArray(a,1,259)==259 && x==0x125603) n|=0x40000000;
  x=0xFF12;
  if (IPXorDisp(&x)==-1 && x==0xFF12) n|=0x80000000;
  ip_slot=NULL;
  "Integer pointer %X DONE\n",n;
}

IntegerPointerProbe;
