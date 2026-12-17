// Compiler/OptPass012.HC and OptPass789A.HC by Terry A. Davis.
// A literal operand can still leave a product, flags or a comparison
// operand in a register after the call.
I64 ILSq() { return SqrI64(-4294967296); }
U64 ILUSq() { return SqrU64(-3); }
I64 ILSign() { return SignI64(-7); }
I64 ILAbs() { return AbsI64(-7); }
I64 ILUpper() { return ToUpper('a'); }
I64 ILMinS() { return MinI64(-7,9); }
I64 ILMaxS() { return MaxI64(-5,-7); }
U64 ILUMin() { return MinU64(-1,5); }
U64 ILUMax() { return MaxU64(1,5); }
I64 ILFAbs() { return Abs(-7.0)(I64); }
I64 ILFSq() { return Sqr(0.125)(I64); }
I64 ILBool() { return ToBool(-0.0); }
I64 ILBool2() { return ToBool(0.125); }
I64 ILBVar(F64 noreg x) { return ToBool(x); }
I64 ILBReg(F64 reg RSI x) { return ToBool(x); }

U0 LiteralIntrinsicProbe()
{
  I64 n=0;
  I64 reg RSI lo;
  I64 reg RDI hi;
  asm { MOV EDX,42 }
  lo=ILSq;
  asm { MOV RDI,RDX }
  if (!lo && hi==1) n|=1;
  asm { MOV EDX,42 }
  lo=ILUSq;
  asm { MOV RDI,RDX }
  if (lo==9 && hi==-6) n|=2;
  lo=ILAbs;
  if (Carry && lo==7 && ILSign==-1) n|=4;
  lo=ILUpper;
  if (Carry && lo=='A' && ToUpper(0x16A)==0x16A) n|=8;
  asm { MOV EDX,42 }
  lo=ILMinS;
  asm { MOV RDI,RDX }
  if (lo==-7 && hi==9) n|=16;
  asm { MOV EDX,42 }
  lo=ILMaxS;
  asm { MOV RDI,RDX }
  if (lo==-5 && hi==-7) n|=32;
  asm { MOV EDX,42 }
  lo=ILUMin;
  asm { MOV RDI,RDX }
  if (lo==5 && hi==5) n|=64;
  lo=ILUMax;
  if (Carry && lo==5) n|=128;
  if (ILFAbs==0x401C000000000000 && ILFSq==0x3F90000000000000) n|=256;
  if (ILBool && ILBool2 && !ToBool(0.0) && ToBool(1(F64)) &&
      ToBool(0.5-0.25) && !ToBool(ToI64(0.125))) n|=512;
  asm { MOV EDX,42 }
  lo=ILBVar(0.125);
  asm { MOV RDI,RDX }
  if (!lo && !hi && ILBVar(1.125)) n|=1024;
  asm { MOV EDX,42 }
  lo=ILBReg(-3.125);
  asm { MOV RDI,RDX }
  if (lo && hi==-3 && !ILBReg(-0.0)) n|=2048;
  "Literal intrinsics %X DONE\n",n;
}

LiteralIntrinsicProbe;
