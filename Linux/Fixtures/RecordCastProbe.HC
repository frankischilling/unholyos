class CRCEmpty {};
extern class CRCForward;
class CRCPair {U32 lo,hi;};
union CRCWord {I64 n; CRCPair pair;};
class CRCWide {I64 a,b;};
class CRCByte {U8 ch;};

I64 RCCast(I64 noreg v)
{
  I64 flags=0;
  if (v(CRCEmpty)(I64)==v)
    flags|=1;
  if (v(CRCForward)(I64)==v)
    flags|=2;
  if ((v)(CRCPair)(I64)==v)
    flags|=4;
  if ((v+1)(CRCWord)(I64)==v+1)
    flags|=8;
  if ((v-1)(CRCEmpty)(I64)==v-1)
    flags|=16;
  if ((v+2)(CRCForward)(I64)==v+2)
    flags|=32;
  if (v(CRCPair).hi==0x22334455 && v(CRCPair).lo==0x778899AA)
    flags|=64;
  v(CRCPair).hi=0x11223344;
  if (v==0x11223344778899AA)
    flags|=128;
  if ((0x1234+0)(CRCByte)(I64)==0x1234)
    flags|=256;
  return flags;
}

I64 RCWord(CRCWide *p)
{
  I64 flags=0,n=p->a;
  if ((&p->a)(CRCPair)(I64)==&p->a)
    flags|=1;
  if ((*p)(I64)==n && p->a(CRCByte)(I64)==n)
    flags|=2;
  if (p->a(CRCByte)++==n && p->a==n+1)
    flags|=4;
  if (--p->a(CRCByte)==n && p->a==n)
    flags|=8;
  if (p->b==0x332211)
    flags|=16;
  return flags;
}

U0 RCProbe()
{
  CRCWide w;
  w.a=0x11223344556677FF;
  w.b=0x332211;
  "Record casts %X %X DONE\n",RCCast(0x22334455778899AA),RCWord(&w);
}

RCProbe;
