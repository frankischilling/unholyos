extern I64 ProbeSeparated(I64 a;I64 b=4,U8 c=2)

I64 ProbeSeparated(I64 a;I64 b=4;U8 c=2;)
{
  return a*100+b*10+c;
}

I64 ProbeEmptyGroups(;I64 a;;I64 b;)
{
  return a*10+b;
}

I64 ProbeTrailingComma(I64 a,)
{
  return a;
}

I64 ProbeAnonymousArgs(I64;I64)
{
  return _anon_;
}

I64 ProbeSeparatedArgv(I64 start;...)
{
  return start+argc*100+argv[0]*10+argv[1];
}

I64 ProbeSeparatorCallback(I64 left;I64 right)
{
  return left-right;
}

I64 ProbeSeparatorIndirect(I64 x;I64 y)
{
  I64 (*op)(I64;I64);
  op=&ProbeSeparatorCallback;
  return op(x,y);
}

U0 ParameterSeparatorProbe()
{
  I64 checks=0;
  if (ProbeSeparated(1,2,3)==123) checks|=1;
  if (ProbeSeparated(7)==742) checks|=2;
  if (ProbeEmptyGroups(4,5)==45) checks|=4;
  if (ProbeSeparatedArgv(3,8,9)==292) checks|=8;
  if (ProbeSeparatorIndirect(5,2)==3) checks|=16;
  if (ProbeTrailingComma(3)==3) checks|=32;
  if (ProbeAnonymousArgs(7,9)==7) checks|=64;
  "Parameter separators %X DONE\n",checks;
}
ParameterSeparatorProbe;
