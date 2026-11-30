I64 BitTableProbe()
{
  I64 i,j,rev,count,res=7;
  if (!rev_bits_table || !set_bits_table || rev_bits_table==set_bits_table)
    return 0;
  for (i=0;i<256;i++) {
    rev=0;
    count=0;
    for (j=0;j<8;j++) {
      rev=(rev<<1)+((i>>j)&1);
      count+=(i>>j)&1;
    }
    if (rev_bits_table[i]!=rev) res&=~2;
    if (set_bits_table[i]!=count) res&=~4;
  }
  return res;
}

"Bit table ABI %X DONE\n",BitTableProbe;
