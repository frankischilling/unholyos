// Terry A. Davis's Compiler/OptPass012.HC and BackFA.HC::ICFUnaryMinus.
I64 FNValue(F64 noreg x) {return (-x)(I64);}
I64 FNLinked(F64 noreg x) {return (-(x*2.0)/2.0)(I64);}
I64 FNTiny(F64 noreg x) {return (-(x/2.0)*2.0)(I64);}
I64 FNTwice(F64 noreg x) {return (-(-x))(I64);}
I64 FNPair(F64 noreg x,F64 noreg y) {return (-x+-y)(I64);}
I64 FNBranch(F64 noreg x,F64 noreg y)
{
  if (y<-x) return 1;
  return 0;
}

U0 FloatNegRun()
{
  F64 s=0x7FF0000000000023(F64),n=0xFFF0000000000001(F64);
  "FP minus fold %X %X %X\n",(-0x7FF0000000000023(F64))(I64),
        (-0xFFF0000000000001(F64))(I64),(-0xFFF8000000000042(F64))(I64);
  "FP minus live %X %X %X\n",FNValue(s),FNValue(n),FNTwice(s);
  "FP minus range %X %X %X\n",FNLinked(0x7FEFFFFFFFFFFFFF(F64)),
        FNTiny(1(F64)),FNPair(1.0,2.0);
  "FP minus sign %X %X %X %d%d DONE\n",FNValue(0.0),
        FNValue(0x8000000000000000(F64)),FNValue(0x7FF0000000000000(F64)),
        FNBranch(2.0,-3.0),FNBranch(2.0,3.0);
}
FloatNegRun;
