// Independent x87 evaluation of FloatChainProbe.HC results 12 through 15.
// The argument layout follows Terry A. Davis's Kernel/KMathA.HC.
// Keep the intermediates on the x87 stack as in Compiler/Templates.HC.
asm {
_FC_X87::
  PUSH RBP
  MOV RBP,RSP
  MOV RDX,U64 16[RBP]

  FLD U64 24[RBP]
  FADD ST0,U64 32[RBP]
  FPTAN
  FFREE ST0
  FINCSTP
  FMUL ST0,U64 40[RBP]
  FSTP U64 [RDX]

  FLD U64 24[RBP]
  FDIV ST0,U64 32[RBP]
  FLD1
  FPATAN
  FMUL ST0,U64 40[RBP]
  FSTP U64 8[RDX]

  FLD U64 24[RBP]
  FMUL ST0,U64 32[RBP]
  FSIN
  FABS
  FSQRT
  FMUL ST0,U64 40[RBP]
  FSTP U64 16[RDX]

  FLD U64 24[RBP]
  FADD ST0,U64 32[RBP]
  FLD1
  FPATAN
  FPTAN
  FFREE ST0
  FINCSTP
  FCOS
  FMUL ST0,U64 40[RBP]
  FSTP U64 24[RDX]
  POP RBP
  RET1 32
}
_extern _FC_X87 U0 FCX87(F64 *out,F64 a,F64 b,F64 c);
