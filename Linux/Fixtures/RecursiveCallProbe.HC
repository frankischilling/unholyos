I64 RecursiveCallStudy(I64 depth)
{
  I64 reg RSI keep=depth;
  if (depth<=0)
    return keep;
  I64 noreg subtotal=RecursiveCallStudy(depth-1);
  return subtotal+keep;
}

extern I64 ForwardCallLeaf(I64 value);

I64 ForwardCallStudy(I64 seed)
{
  I64 reg RSI keep=seed;
  I64 noreg subtotal=ForwardCallLeaf(seed);
  return subtotal+keep;
}

I64 ForwardCallLeaf(I64 value)
{
  return value*3+1;
}

"RR self %d\n",RecursiveCallStudy(5);
"RR forward %d DONE\n",ForwardCallStudy(5);
