I64 RawLinkedCalc(I64 n=9)
{
  I64 i,sum=0;
  for (i=0;i<=n;i++) sum+=i*i;
  return sum;
}

"Raw compiler result %d DONE\n",RawLinkedCalc;
