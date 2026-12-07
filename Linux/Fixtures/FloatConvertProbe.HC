// Exercise the F64 store before ToI64 with values on either side of a tick.
I64 FloatConvertLeft(F64 v,F64 z) {return ToI64(49710*(v-z));}
I64 FloatConvertRight(F64 v,F64 z) {return ToI64((v-z)*49710.0);}
I64 FloatConvertVarLeft(F64 v,F64 z,I64 n) {return ToI64(n*(v-z));}
I64 FloatConvertVarRight(F64 v,F64 z,I64 n) {return ToI64((v-z)*n);}
I64 FloatConvertF64(F64 v,F64 z,F64 n) {return ToI64(n*(v-z));}
I64 FloatConvertSub(F64 v,F64 z) {return ToI64(v-z);}
I64 FloatConvertReturn(F64 v,F64 z) {return 49710*(v-z);}

I64 FloatConvertStore(F64 v,F64 z)
{
  I64 n=49710*(v-z);
  return n;
}

I64 FloatConvertDifference(I64 n,F64 v,F64 z)
{
  return ToI64(n-(v-z));
}

U0 FloatConvertRun()
{
  F64 v=0x3EF518077F8AAA56(F64),z=0x3B90000000000000(F64);
  F64 below=0x3FEFFFFFFFFFFFFF(F64),half=-0x3C90000000000000(F64);
  "FP exact %d %d %d %d %d\n",FloatConvertLeft(v,0),FloatConvertRight(v,0),
      FloatConvertVarLeft(v,0,49710),FloatConvertVarRight(v,0,49710),
      FloatConvertF64(v,0,49710);
  "FP bias %d %d %d %d %d\n",FloatConvertLeft(v,z),FloatConvertRight(v,z),
      FloatConvertVarLeft(v,z,49710),FloatConvertVarRight(v,z,49710),
      FloatConvertF64(v,z,49710);
  "FP implicit %d %d\n",FloatConvertReturn(v,0),FloatConvertStore(v,0);
  "FP sub %d %d DONE\n",FloatConvertSub(below,half),
      FloatConvertDifference(2,below,half);
}

FloatConvertRun;
