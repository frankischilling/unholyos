I64 optimizer_trace;

I64 OptimizerMark(I64 n)
{
  optimizer_trace=optimizer_trace*10+n;
  return n;
}

I64 OptimizerDivFour(I64 n) {return n/4;}
I64 OptimizerDivTwo(I64 n) {return n/2;}
I64 OptimizerDivHigh(I64 n) {return n/0x8000000000000000(I64);}
U64 OptimizerDivUHigh(U64 n) {return n/0x8000000000000000;}
U64 OptimizerRemEight(U64 n) {return n%8;}
U64 OptimizerRemWord(U64 n) {return n%0x100000000;}
U64 OptimizerRemHigh(U64 n) {return n%0x8000000000000000;}
I64 OptimizerRemSigned(I64 n) {return n%8;}
U64 OptimizerChainShr(U64 n) {return (n>>32)>>32;}
I64 OptimizerChainSar(I64 n) {return (n>>33)>>32;}
I64 OptimizerChainShl(I64 n) {return (n<<40)<<35;}
I64 OptimizerChainDiv(I64 n) {return (n/4)>>62;}
I64 OptimizerChainTyped(I64 n) {return (n>>2(U64))>>1;}
I64 OptimizerShiftTyped(I64 n) {return n>>2(U64);}
I64 OptimizerDivTyped(I64 n) {return n/4(U64);}
I64 OptimizerShiftVariableTyped(I64 n,U64 c) {return n>>c;}
I64 OptimizerDivNarrow(I64 n,U8 d) {return n/d;}
I64 OptimizerRemNarrow(I64 n,U8 d) {return n%d;}
I64 OptimizerShiftNarrow(I64 n,U8 c) {return n>>c;}
I64 OptimizerDivNarrowLeft(U8 n,I64 d) {return n/d;}
I64 OptimizerRemNarrowLeft(U8 n,I64 d) {return n%d;}
U64 OptimizerDivWide(I64 n,U64 d) {return n/d;}
U64 OptimizerRemWide(I64 n,U64 d) {return n%d;}
Bool OptimizerShiftTypedNegative(I64 n) {return (n>>2(U64))<0;}
Bool OptimizerShiftChainedNegative(I64 n)
{
  if ((n>>2(U64))<0<1)
    return TRUE;
  return FALSE;
}
Bool OptimizerDivOneNegative(I64 n) {return (n/1(U64))<0;}
I64 OptimizerShiftedRemainder(I64 n) {return (n>>2(U64))%4;}
U64 OptimizerChainVariable(U64 n,I64 first,I64 second)
{
  return (n>>first)>>second;
}

Bool OptimizerHasAnd(U8 *rip)
{
  I64 i;
  U8 buf[256],*prev;
  for (i=0;i<20;i++) {
    prev=rip;
    Ui(buf,&rip,64,,TRUE);
    if (StrMatch("AND",buf))
      return TRUE;
    if (prev==rip || StrMatch("RET",buf))
      break;
  }
  return FALSE;
}

U0 OptimizerProbe()
{
  I64 res=0,n=-17,value,values[3];
  I64 d4,d2,high,denominator=4,mask=0;
  U64 chain_shr,chain_typed;
  I64 chain_sar,chain_shl,chain_div;
  U64 u=0x8000000000000000;
  I8 narrow=127;
  I64 *p=values;
  if (1+2*3==7 && -17/4==-4 && -17%4==-1 &&
      0xFFFFFFFFFFFFFFFF/2==0x7FFFFFFFFFFFFFFF) res|=1;
  if ((1<<70)==64 && (-16>>2)==-4 &&
      (0x8000000000000000>>2)==0x2000000000000000 && ~5==-6) res|=2;
  if (n*8==-136 && 8*n==-136 && n+7==-10 && n-3==-20 &&
      (n>>2)==-5 && u/8==0x1000000000000000) res|=4;
  if (2.5+3*2.0==8.5 && 2.5%1.5==1.0 && 3.0/2.0==1.5 &&
      2.5<3.0 && 2.5>2.0) res|=8;
  if (1<2<3 && !(3<2<4) && (10<20)==1) res|=16;
  optimizer_trace=0;
  if ((0 && OptimizerMark(1)) || ((2+3==5) && OptimizerMark(2))) {
    if (OptimizerMark(3) || OptimizerMark(4)) {
      if (optimizer_trace==23) res|=32;
    }
  }
  optimizer_trace=0;
  value=OptimizerMark(5)*0;
  if (!value && optimizer_trace==5) res|=64;
  optimizer_trace=0;
  if (1<OptimizerMark(2)<4 && optimizer_trace==2) res|=128;
  values[0]=4;
  values[1]=5;
  values[2]=6;
  if (*(p+(1+1))==6 && p[2*0]==4 && narrow+2==129) res|=256;
  if (0 && (1/0)) res=0;
  if (1 || (1/0)) res|=512;
  optimizer_trace=0;
  d4=OptimizerDivFour(OptimizerMark(n));
  d2=OptimizerDivTwo(n);
  high=OptimizerDivHigh(n);
  if (d4==-5 && d2==-9 && high==-1 && optimizer_trace==-17 &&
      OptimizerDivFour(17)==4 && OptimizerDivFour(-16)==-4 &&
      OptimizerDivUHigh(u)==1 && n/denominator==-4 && n%4==-1)
    res|=1024;
  else
    "Optimizer power division %d %d %d %d\n",d4,d2,high,optimizer_trace;
  if (OptimizerHasAnd(&OptimizerRemEight)) mask|=1;
  if (OptimizerHasAnd(&OptimizerRemWord)) mask|=2;
  if (OptimizerHasAnd(&OptimizerRemHigh)) mask|=4;
  if (mask==7 && OptimizerRemEight(u+7)==7 &&
      OptimizerRemWord(0xFEDCBA9876543210)==0x76543210 &&
      OptimizerRemHigh(0xFFFFFFFFFFFFFFFF)==0x7FFFFFFFFFFFFFFF &&
      OptimizerRemSigned(n)==-1 && !OptimizerHasAnd(&OptimizerRemSigned))
    res|=2048;
  else
    "Optimizer remainder masks %d\n",mask;
  chain_shr=OptimizerChainShr(u+17);
  chain_sar=OptimizerChainSar(n);
  chain_shl=OptimizerChainShl(1);
  chain_div=OptimizerChainDiv(n);
  chain_typed=OptimizerChainTyped(n);
  if (chain_shr==u+17 && chain_sar==-9 && chain_shl==2048 &&
      chain_div==-17 && chain_typed==-3 &&
      !OptimizerChainVariable(u+17,32,32) && !((1<<40)<<35))
    res|=4096;
  else
    "Optimizer shift chains %X %d %d %d %X\n",
          chain_shr,chain_sar,chain_shl,chain_div,chain_typed;
  if (OptimizerShiftTyped(n)==-5 && OptimizerDivTyped(n)==-5 &&
      OptimizerShiftVariableTyped(n,2)==0x3FFFFFFFFFFFFFFB &&
      !OptimizerShiftTypedNegative(n) && !OptimizerShiftChainedNegative(n) &&
      OptimizerDivOneNegative(n) &&
      OptimizerShiftedRemainder(n)==-1 &&
      (-17>>2(U64))==0x3FFFFFFFFFFFFFFB)
    res|=8192;
  else {
    "Optimizer typed ops %X %X %X\n",OptimizerShiftTyped(n),
          OptimizerDivTyped(n),OptimizerShiftVariableTyped(n,2);
    "Optimizer typed flags %d %d %X\n",OptimizerShiftTypedNegative(n),
          OptimizerDivOneNegative(n),(-17>>2(U64));
    "Optimizer typed chain and remainder %d %d\n",
          OptimizerShiftChainedNegative(n),OptimizerShiftedRemainder(n);
  }
  if (OptimizerDivNarrow(n,4)==-4 && OptimizerRemNarrow(n,4)==-1 &&
      OptimizerShiftNarrow(n,2)==-5 && OptimizerDivNarrowLeft(250,-4)==-62 &&
      OptimizerRemNarrowLeft(250,-4)==2 &&
      OptimizerDivWide(n,4)==0x3FFFFFFFFFFFFFFB && OptimizerRemWide(n,4)==3 &&
      -17/4(U8)==0x3FFFFFFFFFFFFFFB && -17%4(U8)==3 &&
      (-17>>2(U8))==0x3FFFFFFFFFFFFFFB)
    res|=16384;
  else {
    "Optimizer mixed narrow %X %X %X\n",OptimizerDivNarrow(n,4),
          OptimizerRemNarrow(n,4),OptimizerShiftNarrow(n,2);
    "Optimizer mixed reversed %X %X\n",OptimizerDivNarrowLeft(250,-4),
          OptimizerRemNarrowLeft(250,-4);
    "Optimizer mixed wide %X %X\n",OptimizerDivWide(n,4),OptimizerRemWide(n,4);
    "Optimizer mixed literals %X %X %X\n",-17/4(U8),-17%4(U8),(-17>>2(U8));
  }
  "Optimizer probe %03X\n",res;
}

OptimizerProbe;
