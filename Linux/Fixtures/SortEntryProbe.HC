// Terry A. Davis's Kernel/QSort.HC. The two helpers take different pivot storage.
I64 sort_entry_calls;
U8 *sort_entry_pivot;

I64 SortEntryWord(I64 *a,I64 *b)
{
  sort_entry_calls++;
  return *a-*b;
}

I64 SortEntryRecord(U8 *a,U8 *b)
{
  if (b!=sort_entry_pivot) sort_entry_calls=-1000;
  sort_entry_calls++;
  return *a-*b;
}

U0 SortEntryProbe()
{
  U0 (*words)(I64 *,I64,I64),(*records)(U8 *,I64,I64,I64,U8 *);
  U8 *stk=GetRSP,data[12],tmp[8];
  I64 a[4],i,bits=0;
  words=&QSort2a;
  records=&QSort2b;
  for (i=0;i<4;i++) {
    a[i]=3-i;
    data[i*3]=3-i;
    data[i*3+1]=i;
    data[i*3+2]=42;
  }
  sort_entry_calls=0;
  (*words)(a,1,&SortEntryWord);
  if (sort_entry_calls==2 && a[0]==3) bits|=1;
  (*words)(a,4,&SortEntryWord);
  if (!a[0] && a[1]==1 && a[2]==2 && a[3]==3) bits|=2;
  MemSet(tmp,0xA5,sizeof(tmp));
  sort_entry_pivot=tmp+4;
  sort_entry_calls=0;
  (*records)(data,4,3,&SortEntryRecord,tmp+1);
  for (i=0;i<4;i++)
    if (data[i*3]!=i || data[i*3+1]!=3-i || data[i*3+2]!=42) break;
  if (i==4 && sort_entry_calls>0) bits|=4;
  if (tmp[0]==0xA5 && tmp[7]==0xA5 && tmp[6]==42 && GetRSP==stk) bits|=8;
  "Sort entries %X DONE\n",bits;
}

SortEntryProbe;
