F64 FoldAdd(F64 x) {return x+1.0+-1.0;}
F64 FoldSub(F64 x) {return x+1.0-1.0;}
F64 FoldGroup(F64 x) {return x+(1.0-1.0);}
F64 FoldLeft(F64 x) {return 1.0+(x-1.0);}
F64 FoldMixed(F64 x) {return x+1-1;}
F64 FoldSubLeft(F64 x) {return (1.0-x)-1.0;}
F64 FoldReverse(F64 x) {return 1.0-(1.0-x);}
F64 FoldSubAdd(F64 x) {return (x-1.0)+1.0;}
F64 FoldNegativeZero(F64 x) {return x+0x8000000000000000(F64);}
F64 FoldAddZero(F64 x) {return 0.0+x;}
F64 FoldFromZero(F64 x) {return 0.0-x;}
F64 FoldMulRight(F64 x) {return x*1.0;}
F64 FoldMulLeft(F64 x) {return 1.0*x;}
F64 FoldMulPair(F64 x) {return (2.0*x)*0.5;}
I64 FoldImplicit(F64 x) {return (x+1.0)+0.0;}
I64 FoldExplicit(F64 x) {return ToI64((x+1.0)+0.0);}
F64 FoldMemAdd(F64 *x) {return x[1]+1.0;}
F64 FoldMemSub(F64 *x) {return x[1]-1.0;}
F64 FoldMemReverseSub(F64 *x) {return 1.0-x[1];}
F64 FoldMemDiv(F64 *x) {return x[1]/0x400921FB54442D18(F64);}

Bool FoldCompare(F64 x)
{
  if (2.0>((x+1.0)+0.0)) return TRUE;
  return FALSE;
}

// Psalmody compares a stored triplet length with a folded constant.
Bool FoldTriplet(F64 duration)
{
  if (duration<=2*.25/3) return TRUE;
  return FALSE;
}

F64 FoldNoteLength(F64 duration) {return 2.0*duration/3.0;}

I64 fold_calls=0;
F64 FoldCount(F64 x)
{
  fold_calls++;
  return x;
}

U0 FloatFoldRun()
{
  U64 i,res;
  F64 x,values[2];
  for (i=0;i<2;i++) {
    if (i)
      x=0x8000000000000000(F64);
    else
      x=0x3B90000000000000(F64);
    res=0;
    if (FoldAdd(x)(U64)==x(U64)) res|=1;
    if (FoldSub(x)(U64)==x(U64)) res|=2;
    if (FoldGroup(x)(U64)==x(U64)) res|=4;
    if (FoldLeft(x)(U64)==x(U64)) res|=8;
    if (FoldMixed(x)(U64)==x(U64)) res|=0x10;
    if (FoldSubLeft(x)(U64)==(-x)(U64)) res|=0x20;
    if (FoldReverse(x)(U64)==0) res|=0x40;
    if (FoldSubAdd(x)(U64)==x(U64)) res|=0x80;
    if (FoldNegativeZero(x)(U64)==x(U64)) res|=0x100;
    if (FoldAddZero(x)(U64)==x(U64)) res|=0x200;
    if (FoldFromZero(x)(U64)==(-x)(U64)) res|=0x400;
    "FP fold %d %X\n",i,res;
  }

  x=0x7FF0000000000023(F64);
  "FP fold mul %X %X %X\n",FoldMulRight(x)(U64),
      FoldMulLeft(x)(U64),FoldMulPair(x)(U64);
  x=0x3FEFFFFFFFFFFFFF(F64);
  "FP fold convert %d %d\n",FoldImplicit(x),FoldExplicit(x);
  "FP fold branch %d %d\n",FoldCompare(x),FoldTriplet(FoldNoteLength(0.25));
  values[1]=0x3FF4000000000000(F64);
  "FP fold memory %d %d %d ",FoldMemAdd(values)(U64)==0x4002000000000000,
      FoldMemSub(values)(U64)==0x3FD0000000000000,
      FoldMemReverseSub(values)(U64)==0xBFD0000000000000;
  values[1]=1.0;
  "%X\n",FoldMemDiv(values)(U64);
  x=(FoldCount(x)+1.0)-1.0;
  "FP fold call %d %X DONE\n",fold_calls,x(U64);
}

FloatFoldRun;
