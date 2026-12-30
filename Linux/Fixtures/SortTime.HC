// Nine samples of the sort paths in Terry A. Davis's Kernel/QSort.HC.
// Copying input and checking order and complete records stay outside GetTSC.
I64 SortTimeCompareValue(I64 a,I64 b) {return a-b;}
I64 SortTimeCompareWord(I64 *a,I64 *b) {return *a-*b;}
I64 SortTimeCompareSmall(U8 *a,U8 *b) {return *a-*b;}

// Use the same callback instructions on both guests to time the scans
// independently of the compiler's choice of registers and stack frame.
asm {
_SORT_TIME_VALUE::
  MOV RAX,U64 8[RSP]
  SUB RAX,U64 16[RSP]
  RET1 16
_SORT_TIME_WORD::
  MOV RAX,U64 8[RSP]
  MOV RDX,U64 16[RSP]
  MOV RAX,U64 [RAX]
  SUB RAX,U64 [RDX]
  RET1 16
}
_extern _SORT_TIME_VALUE I64 SortTimeValue(I64 a,I64 b);
_extern _SORT_TIME_WORD I64 SortTimeWord(I64 *a,I64 *b);

U64 SortTimeKey(U8 *record,I64 width)
{
  U64 key=0;
  MemCpy(&key,record,width);
  return key;
}

I64 SortTimeSlot(U64 key)
{
  return (key*0x9E3779B97F4A7C15)(U64)>>50;
}

I64 SortTimeCompare(U8 *a,U8 *b,I64 width)
{
  if (width==8)
    return SortTimeCompareWord(a,b);
  return SortTimeCompareSmall(a,b);
}

Bool SortTimeCheck(U8 *a,U8 *b,I64 width,
                  U64 *keys,I64 *initial,I64 *remaining)
{
  I64 i,slot;
  U64 key;
  if (MemCmp(a+8192*width,b+8192*width,65536-8192*width))
    return FALSE;
  MemCpy(remaining,initial,16384*sizeof(I64));
  for (i=0;i<8192;i++) {
    if (i && SortTimeCompare(b+(i-1)*width,b+i*width,width)>0)
      return FALSE;
    key=SortTimeKey(b+i*width,width);
    slot=SortTimeSlot(key);
    while (initial[slot] && keys[slot]!=key)
      slot=(slot+1)&16383;
    // Every output consumes one original record, including its payload bytes.
    if (!initial[slot] || !remaining[slot])
      return FALSE;
    remaining[slot]--;
  }
  return TRUE;
}

// Two-word records as used by Sort with two lines per entry.
U0 SortPairsTime()
{
  I64 i,j,t,id,*a=MAlloc(8192*16),*b=MAlloc(8192*16);
  U8 seen[1024];
  for (i=0;i<8192;i++) {
    a[i*2]=i*757%541;
    a[i*2+1]=i;
  }
  for (j=0;j<9;j++) {
    MemCpy(b,a,8192*16);
    t=GetTSC;
    QSort(b,8192,16,&SortTimeCompareWord);
    t=GetTSC-t;
    MemSet(seen,0,sizeof(seen));
    for (i=0;i<8192;i++) {
      id=b[i*2+1];
      if (id<0 || id>=8192 || Bts(seen,id) || a[id*2]!=b[i*2] ||
          i && b[i*2-2]>b[i*2])
        throw('Sort');
    }
    "Sort clocks 6 %d %d\n",j,t;
  }
  Free(b);
  Free(a);
}

U0 SortTime()
{
  I64 i,j,mode,width,t,slot;
  U64 key,saved;
  I64 *a=MAlloc(65536);
  U8 *b=MAlloc(65536);
  U64 *keys=MAlloc(16384*sizeof(U64));
  I64 *initial=MAlloc(16384*sizeof(I64)),*remaining=MAlloc(16384*sizeof(I64));
  for (i=0;i<8192;i++)
    a[i]=i*757%541;
  for (mode=0;mode<6;mode++) {
    width=8;
    if (mode==2) width=4;
    if (mode==3) width=7;
    MemSet(initial,0,16384*sizeof(I64));
    for (i=0;i<8192;i++) {
      key=SortTimeKey(a(U8 *)+i*width,width);
      slot=SortTimeSlot(key);
      while (initial[slot] && keys[slot]!=key)
        slot=(slot+1)&16383;
      keys[slot]=key;
      initial[slot]++;
    }
    for (j=0;j<9;j++) {
      MemCpy(b,a,65536);
      t=GetTSC;
      switch (mode) {
        case 0: QSortI64(b,8192,&SortTimeCompareValue); break;
        case 1: QSort(b,8192,8,&SortTimeCompareWord); break;
        case 2: QSort(b,8192,4,&SortTimeCompareSmall); break;
        case 3: QSort(b,8192,7,&SortTimeCompareSmall); break;
        case 4: QSortI64(b,8192,&SortTimeValue); break;
        case 5: QSort(b,8192,8,&SortTimeWord); break;
      }
      t=GetTSC-t;
      if (!SortTimeCheck(a,b,width,keys,initial,remaining))
        throw('Sort');
      if (!j) {
        // Duplicating the first higher key keeps order but changes the multiset.
        i=1;
        while (i<8192 && !SortTimeCompare(b+(i-1)*width,b+i*width,width))
          i++;
        if (i==8192)
          throw('Sort');
        saved=SortTimeKey(b+(i-1)*width,width);
        MemCpy(b+(i-1)*width,b+i*width,width);
        if (SortTimeCheck(a,b,width,keys,initial,remaining))
          throw('Sort');
        MemCpy(b+(i-1)*width,&saved,width);
      }
      "Sort clocks %d %d %d\n",mode,j,t;
    }
  }
  Free(remaining);
  Free(initial);
  Free(keys);
  Free(b);
  Free(a);
  SortPairsTime;
  "Sort timing DONE\n";
}
SortTime;
