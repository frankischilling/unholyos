// Op codes from Terry A. Davis's Compiler/CompilerA.HH at c26482bb.
_intern 0xB2 F64 FCSqr(F64 x);
_intern 0xB3 F64 FCAbs(F64 x);
_intern 0xB4 F64 FCSqrt(F64 x);
_intern 0xB5 F64 FCSin(F64 x);
_intern 0xB6 F64 FCCos(F64 x);
_intern 0xB7 F64 FCTan(F64 x);
_intern 0xB8 F64 FCATan(F64 x);

public U0 _FloatChain(F64 *out,F64 a,F64 b,F64 c)
{
  F64 d;
  out[0]=FCSqr(a+b);
  out[1]=FCSqr(a*b);
  out[2]=FCSqr(a/b);
  out[3]=FCSqr(a)*b;
  out[4]=FCSqr(FCSqr(a)-b);
  out[5]=10.0*FCSqr(FCSqr(FCSqr(a+b)-c));
  out[6]=FCAbs(a*b)+c;
  out[7]=FCAbs(a/b)*c;
  out[8]=FCSqr(FCAbs(a-b));
  out[9]=FCAbs(FCSqr(a)-b);
  d=a+b;
  out[10]=FCSqr(d);
  d=a/b;
  out[11]=FCAbs(d)*c;
  out[12]=FCTan(a+b)*c;
  out[13]=FCATan(a/b)*c;
  out[14]=FCSqrt(FCAbs(FCSin(a*b)))*c;
  out[15]=FCCos(FCTan(FCATan(a+b)))*c;
}
