// Exercise the indexed emitter separately from the linked JIT and AOT tests.
I64 FOIndexedValue(F64 noreg x,F64 noreg y)
{
  return (x<y)+2*(x<=y)+4*(x>y)+8*(x>=y);
}

I64 FOIndexedConstant()
{
  return (0x7FF8000000000023(F64)<1.0)+2*(1.0<=0x7FF8000000000023(F64))+
         4*(1.0>0x7FF8000000000023(F64))+8*(0x7FF8000000000023(F64)>=1.0);
}

I64 FOIndexedBranch(F64 noreg x,F64 noreg y)
{
  I64 r=0;
  if (x<y) r|=1;
  if (x<=y) r|=2;
  if (x>y) r|=4;
  if (x>=y) r|=8;
  return r;
}

I64 FOIndexedNeg(F64 noreg x) {return (-x)(I64);}

U0 FOIndexedRun()
{
  F64 q=0x7FF8000000000023(F64);
  "FP indexed minus %X %X %X\n",(-0x7FF0000000000023(F64))(I64),
        FOIndexedNeg(0xFFF0000000000001(F64)),FOIndexedNeg(0.0);
  "FP indexed %X %X%X %X%X%X ",FOIndexedConstant,
        FOIndexedValue(q,1.0),FOIndexedValue(1.0,q),FOIndexedValue(1.0,2.0),
        FOIndexedValue(2.0,1.0),FOIndexedValue(0.0,0x8000000000000000(F64));
  "%X%X DONE\n",FOIndexedBranch(q,1.0),FOIndexedBranch(1.0,q);
}
FOIndexedRun;
