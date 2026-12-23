// Terry A. Davis's Demo/Exceptions.HC warns against returning from catch.
// The UnholyOS storage tests use this extension in both kinds of frame.
I64 CatchReturnArg(I64 n)
{
  try {
    if (n) throw('Arg',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    return n+1;
  }
  return 7;
}

I64 CatchReturnNested()
{
  I64 reg R12 keep=17;
  I64 noreg local=25;
  try {
    throw('Outer',TRUE);
  } catch {
    try {
      throw('Inner',TRUE);
    } catch {
      Fs->catch_except=TRUE;
      return keep+local;
    }
  }
  return -1;
}

U0 CatchReturnProbe()
{
  I64 reg R12 saved=63;
  I64 bits=0;
  CExcept *last=Fs->last_except;
  U8 *stack=GetRSP;
  if (CatchReturnArg(41)==42) bits|=1;
  if (CatchReturnArg(0)==7) bits|=2;
  if (CatchReturnNested==42 && saved==63) bits|=4;
  if (Fs->last_except==last) bits|=8;
  if (GetRSP==stack) bits|=16;
  "Catch return %X DONE\n",bits;
}
CatchReturnProbe;
