class CSortRecord4
{
  I16 key;
  U16 tag;
};

U8 sort4_bytes[26];
CSortRecord4 *sort4_base,*sort4_pivot;
I64 sort4_calls,sort4_trace,sort4_bad;

I64 Sort4Compare(CSortRecord4 *a,CSortRecord4 *b)
{
  if (!sort4_pivot)
    sort4_pivot=b;
  if (b!=sort4_pivot || a<sort4_base || a>=sort4_base+6 ||
      (a(U8 *)-sort4_bytes-1)&3)
    sort4_bad=1;
  sort4_calls++;
  sort4_trace=sort4_trace*31+7*a->tag+b->tag;
  return a->key-b->key;
}

U0 Sort4Probe()
{
  I64 i,tags=0;
  sort4_base=(sort4_bytes+1)(CSortRecord4 *);
  for (i=0;i<6;i++) {
    sort4_base[i].key=2-2*(i&1);
    sort4_base[i].tag=i;
  }
  sort4_base[3].key=-1;
  sort4_bytes[0]=0xAB;
  sort4_bytes[25]=0xCD;
  sort4_pivot=sort4_bad=sort4_trace=sort4_calls=0;
  QSort(sort4_base,6,4,&Sort4Compare);
  for (i=0;i<6;i++)
    tags=tags*16+sort4_base[i].tag;
  "Sort4 %d %X %d %X %X %X\n",sort4_calls,sort4_trace,sort4_bad,
      sort4_bytes[0],sort4_bytes[25],tags;
}

Sort4Probe;
