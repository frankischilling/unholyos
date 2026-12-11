I64 UTNeg8(U8 n) {return -n<0;}
I64 UTNeg16(U16 n) {return -n<0;}
I64 UTNeg32(U32 n) {return -n<0;}
I64 UTNeg64(U64 n) {return -n<0;}
I64 UTNot(F64 n) {return (!n)(I64);}
I64 UTCom(F64 n) {return (~n)(I64);}
I64 UTComDiv(F64 n) {return (~n)(I64)/2;}

U0 UTRun()
{
  "UT neg %d %d %d %d\n",UTNeg8(3),UTNeg16(3),UTNeg32(3),UTNeg64(3);
  "UT not %X %X %X %X\n",UTNot(0.0),UTNot(-0.0),(!0.0)(I64),(!-0.0)(I64);
  "UT com %X %X %X DONE\n",UTCom(0.0),UTComDiv(0.0),(~0.0)(I64);
}
UTRun;
