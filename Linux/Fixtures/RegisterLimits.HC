#include "B:/Reg.HC"

// Compiler/CompilerA.HH and Kernel/KernelB.HH, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c.
_intern 0xAB I64i RAMin(I64i a,I64i b);
_intern 0xAC U64i RAMinU(U64i a,U64i b);
_intern 0xAD I64i RAMax(I64i a,I64i b);
_intern 0xAE U64i RAMaxU(U64i a,U64i b);

I64i RALow(I64i reg RSI n)
{
  return RAMin(RAArg(n),RAArg(7));
}

U64i RAHigh(U64i reg RSI n)
{
  return RAMaxU(RAArg(n),RAArg(7));
}

I64i RAHidden(I64i noreg n)
{
  asm { MOV R9,42 }
  return n;
}

I64i RADirect(I64i reg RSI n)
{
  return RAMax(RAHidden(n),RAArg(7));
}

U64i RALowU(U64i reg RSI n)
{
  return RAMinU(RAArg(n),RAArg(7));
}

I64i RAIndirect(I64i reg RSI n)
{
  I64i noreg (*fn)(I64i n);
  fn=&RAHidden;
  return RAMax((*fn)(n),RAArg(7));
}

U64i RANested(U64i reg RSI a,U64i reg RDI b)
{
  return RAArg(a)+RAMinU(RAArg(b),RAArg(7));
}

public I64i _RegisterLimits()
{
  I64i bits=0;
  if (RALow(-13)==-13 && RALow(12)==7) bits|=1;
  if (RAHigh(-13)==-13 && RAHigh(3)==7) bits|=2;
  if (RADirect(2)==42 && RADirect(99)==99) bits|=4;
  if (RAIndirect(2)==7 && RAIndirect(99)==99) bits|=8;
  if (RALowU(-1)==7 && RALowU(0)==0 &&
      RANested(100,3)==103 && RANested(9,-1)==16) bits|=16;
  return bits;
}
