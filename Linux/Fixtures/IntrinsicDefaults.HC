_intern IC_MIN_I64 I64 IDMin(I64 a=17,I64 b=9);
_intern IC_SQR F64 IDSquare(F64 d=2.5);
_intern IC_STRLEN I64 IDLength(U8 *s="abcde");
_intern IC_MAX_U64 U8 *IDName(U8 *p,U8 *name=lastclass);

class IDRecord
{
  I64 value;
};

U0 IDProbe()
{
  I64 bits=0,n=3;
  IDRecord *p=NULL;
  if (IDMin==9 && IDMin()==9 && IDMin(,)==9) bits|=1;
  if (IDMin(,24)==17 && IDMin(5)==5 && IDMin(12,)==9) bits|=2;
  if (IDMin(n++)==3 && n==4 && IDMin(,n++)==4 && n==5) bits|=4;
  F64 a=IDSquare,b=IDSquare(),c=IDSquare(3);
  if (a(U64)==0x4019000000000000 && b(U64)==0x4019000000000000 &&
      c(U64)==0x4022000000000000) bits|=8;
  if (IDLength==5 && IDLength()==5 && IDLength("xx")==2) bits|=16;
  if (!StrCmp(IDName(p),"IDRecord")) bits|=32;
  "Intrinsic defaults %X DONE\n",bits;
}
IDProbe;
#include "B:/BASE.HC"
