I64 GotoAOT(I64 n)
{
  I64 noreg result=n;
  goto check;
  result=1000;
again:
  result+=2;
check:
  if (result<5)
    goto again;
  goto add;
  result=1000;
add:
  asm {
    ADD U64 &result[RBP],37
    JMP finished
  }
  result=1000;
finished:
  return result;
}

I64 NativeGotoAOT(I64 n)
{
again:
  if (n<5) {
    n++;
    goto again;
  }
  return n;
}

"goto %d %d\n",GotoAOT(3),NativeGotoAOT(1);
