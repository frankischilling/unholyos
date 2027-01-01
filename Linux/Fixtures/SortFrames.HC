// Kernel/QSort.HC by Terry A. Davis. Walk the actual comparator and heap
// frames while their argument slots and scratch buffer are still live.
I64 sf_mode,sf_width,sf_count,sf_depth,sf_allocs,sf_frees;
I64 sf_bad_target,sf_expected_target;
I64 sf_gap[3],sf_target,sf_pivot_gap,sf_alloc_gap,sf_free_gap;
I64 sf_stack[3][5],sf_return[3],sf_heap[2][3],sf_request;
U8 *sf_base,*sf_tmp,*sf_first;
CTask *sf_owner;

U0 SortAllocate(U8 *p)
{
  I64 *bp=GetRBP;
  if (Fs!=sf_owner) return;
  sf_allocs++;
  sf_tmp=p;
  sf_heap[0][0]=Caller(1);
  sf_heap[0][1]=Caller(2);
  sf_heap[0][2]=Caller(3);
  bp=*bp;
  if (ChkPtr(bp)) {
    sf_request=bp[2];
    sf_alloc_gap=*bp-bp(U8 *);
  }
}

U0 SortRelease(U8 *p)
{
  I64 *bp=GetRBP;
  if (Fs!=sf_owner || p!=sf_tmp) return;
  sf_frees++;
  bp=*bp;
  if (ChkPtr(bp)) sf_free_gap=*bp-bp(U8 *);
  sf_heap[1][0]=Caller(1);
  sf_heap[1][1]=Caller(2);
  sf_heap[1][2]=Caller(3);
}

I64 SortCompare(I64 a,I64 b)
{
  I64 *bp=GetRBP,i,j;
  sf_count++;
  if (bp[4]!=sf_expected_target) sf_bad_target++;
  if (sf_count==1)
    sf_first=b;
  if (sf_count==12) {
    sf_depth=0;
    sf_target=bp[4];
    sf_pivot_gap=*bp-b;
    for (i=0;i<=2;i++) {
      sf_gap[i]=*bp-bp(U8 *);
      sf_return[i]=Caller(i+1);
      bp=*bp;
      if (!ChkPtr(bp)) break;
      for (j=0;j<5;j++) sf_stack[i][j]=bp[j+2];
      sf_depth++;
    }
    if (sf_mode==1 && sf_first==b || sf_mode==2 &&
        (sf_first!=b || b!=sf_tmp+sf_width)) sf_depth=0;
  }
  if (!sf_mode) return a-b;
  return *a(U8 *)-*b(U8 *);
}

Bool SortSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool SortFramesCase(I64 mode,I64 width)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp=GetRSP,*part;
  U8 data[257*8+2];
  I64 i,j,fp=&SortCompare;
  sf_mode=mode;
  sf_width=width;
  sf_expected_target=fp;
  sf_base=data+1;
  sf_tmp=NULL;
  sf_request=sf_allocs=sf_frees=sf_count=sf_depth=sf_bad_target=0;
  MemSet(data,0,sizeof(data));
  data[0]=data[1+width*8]=0xA5;
  for (i=0;i<8;i++) {
    sf_base[width*i]=7-i;
    if (mode==2)
      for (j=1;j<width;j++) sf_base[width*i+j]=(7-i)*17+j;
  }
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&SortAllocate;
    ext[EXT_HEAPLOG_FREE]=&SortRelease;
    sf_owner=Fs;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (!mode)
      QSortI64(sf_base,8,fp);
    else
      QSort(sf_base,8,width,fp);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    sf_owner=NULL;
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  if (GetRSP!=sp || sf_depth!=3 || data[0]!=0xA5 || data[1+width*8]!=0xA5)
    return FALSE;
  for (i=0;i<8;i++) {
    if (sf_base[width*i]!=i) return FALSE;
    if (mode==2)
      for (j=1;j<width;j++)
        if (sf_base[width*i+j]!=((i*17+j)&255)) return FALSE;
  }
  part="QSortI64";
  if (sf_target!=fp || sf_bad_target) return FALSE;
  if (!mode && (sf_gap[0]!=128 || sf_gap[1]!=128)) return FALSE;
  if (mode==1 && (sf_gap[0]!=120 || sf_gap[1]!=120 ||
      sf_gap[2]!=88 || sf_pivot_gap!=32)) return FALSE;
  if (mode==2 && (sf_gap[0]!=136 || sf_gap[1]!=152 || sf_gap[2]!=104))
    return FALSE;
  if (mode==1) part="QSort2a";
  if (mode==2) part="QSort2b";
  if (!SortSite(sf_return[0],part) || !SortSite(sf_return[1],part)) return FALSE;
  for (i=0;i<2;i++) {
    if (sf_stack[i][0]!=sf_base || sf_stack[i][1]!=4+i*4) return FALSE;
    j=2;
    if (mode==2 && sf_stack[i][j++]!=width) return FALSE;
    if (sf_stack[i][j++]!=fp) return FALSE;
    if (mode==2 && sf_stack[i][j]!=sf_tmp) return FALSE;
  }
  if (!mode)
    return SortSite(sf_return[2],"SortFramesCase") && !sf_allocs && !sf_frees;
  if (!SortSite(sf_return[2],"QSort") || sf_stack[2][0]!=sf_base ||
      sf_stack[2][1]!=8 || sf_stack[2][2]!=width || sf_stack[2][3]!=fp)
    return FALSE;
  if (mode==1) return !sf_allocs && !sf_frees;
  return sf_allocs==1 && sf_frees==1 && sf_request==2*width &&
    sf_alloc_gap==80 && sf_free_gap==72 &&
    SortSite(sf_heap[0][0],"MAlloc") && SortSite(sf_heap[1][0],"Free") &&
    SortSite(sf_heap[0][1],"QSort") && SortSite(sf_heap[1][1],"QSort") &&
    SortSite(sf_heap[0][2],"SortFramesCase") && SortSite(sf_heap[1][2],"SortFramesCase");
}

I64 SortAbort(I64 a,I64 b)
{
  throw('SortStop');
  return a-b;
}

Bool SortUnwind(I64 which)
{
  I64 noreg seen=0;
  I64 a[2];
  U8 noreg *sp=GetRSP;
  CExcept noreg *top=Fs->last_except;
  a[0]=1;
  a[1]=0;
  try {
    if (which)
      QSort(a,2,8,&SortAbort);
    else
      QSortI64(a,2,&SortAbort);
  } catch {
    seen=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (sp!=GetRSP) return FALSE;
  return seen=='SortStop' && top==Fs->last_except &&
    a[0]==1 && !a[1];
}

Bool SortDirection()
{
  U0 (*records)(U8 *,I64,I64,I64,U8 *);
  U8 data[5],tmp[8];
  records=&QSort2b;
  MemSet(tmp,0xA5,sizeof(tmp));
  data[2]=1;
  data[3]=2;
  data[4]=3;
  sf_mode=2;
  sf_count=0;
  PUSHFD
  CLI
  STD
  (*records)(data+2,1,3,&SortCompare,tmp+1);
  CLD
  POPFD
  return tmp[0]==0xA5 && tmp[3]==0xA5 && tmp[4]==1 && tmp[5]==2 &&
    tmp[6]==3 && tmp[7]==0xA5 && sf_count==2;
}

I64 SortWordDir()
{
  I64 a[2],flags1,flags2;
  a[0]=2;
  a[1]=1;
  sf_mode=0;
  sf_count=0;
  PUSHFD
  CLI
  STD
  QSortI64(a,2,&SortCompare);
  flags1=GetRFlags;
  CLD
  sf_mode=1;
  STD
  QSort(a,2,8,&SortCompare);
  flags2=GetRFlags;
  CLD
  POPFD
  return (flags1>>10&1)+2*(flags2>>10&1);
}

I64 sf_directions;

I64 SortSetDir(U8 *a,U8 *b)
{
  I64 flags=GetRFlags,d=*a-*b;
  sf_directions=sf_directions*2+(flags>>10&1);
  sf_count++;
  STD
  return d;
}

I64 SortRecordDir(Bool direct)
{
  U0 (*records)(U8 *,I64,I64,I64,U8 *);
  I64 width,flags,bits=0,expected;
  U8 a[51],tmp[34];
  records=&QSort2b;
  for (width=1;width<=17;width++) {
    a[0]=3;
    a[width]=2;
    a[width*2]=1;
    sf_count=sf_directions=0;
    PUSHFD
    CLI
    STD
    if (direct)
      (*records)(a,3,width,&SortSetDir,tmp);
    else
      QSort(a,3,width,&SortSetDir);
    flags=GetRFlags;
    CLD
    POPFD
    // Only the pivot copy and the first swap call MemCpy. The public
    // eight-byte path uses scalar operations throughout.
    expected=5;
    if (!direct && width==8) expected=15;
    if (sf_directions==expected && sf_count==4 && flags>>10&1 &&
        a[0]==1 && a[width]==2 && a[width*2]==3)
      bits|=1<<(width-1);
  }
  return bits;
}

// The low byte is the key. The next byte identifies the original record.
I64 sf_stop,sf_calls;
U8 sf_trace[24];

I64 SortTrace(I64 a,I64 b)
{
  if (sf_mode) {
    a=*a(U16 *);
    b=*b(U16 *);
  }
  if (sf_calls<sizeof(sf_trace))
    sf_trace[sf_calls]=(a>>8)*16+(b>>8);
  if (++sf_calls==sf_stop) throw('SortStop');
  return (a&255)-(b&255);
}

Bool SortTraceCase(I64 mode,I64 stop)
{
  static U8 keys[8]={4,1,3,1,2,1,2,3};
  static U8 pairs[23]={0x04,0x74,0x64,0x14,0x24,0x54,0x34,0x44,0x44,
    0x65,0x35,0x15,0x55,0x35,0x55,0x16,0x66,0x66,0x20,0x00,0x70,0x27,0x77};
  static U8 partial[8]={3,5,1,6,4,2,0,7},complete[8]={5,3,1,6,4,7,2,0};
  static I64 widths[8]={8,8,16,3,17,33,65,257};
  I64 i,j,id;
  U8 data[8*257+2],scratch[2*257+2];
  I64 noreg caught=0,width=widths[mode];
  U8 noreg *a=data+1,*tmp=scratch+1;
  U8 noreg *sp=GetRSP;
  CExcept noreg *top=Fs->last_except;
  U0 (*records)(U8 *,I64,I64,I64,U8 *);
  records=&QSort2b;
  sf_mode=mode;
  sf_stop=stop;
  sf_calls=0;
  MemSet(data,0,sizeof(data));
  MemSet(scratch,0xA5,sizeof(scratch));
  data[0]=a[width*8]=0xA5;
  for (i=0;i<8;i++) {
    a[i*width]=keys[i];
    a[i*width+1]=i;
    if (mode>=2)
      for (j=2;j<width;j++) a[i*width+j]=i*17+j;
  }
  try {
    if (!mode) QSortI64(a,8,&SortTrace);
    else if (mode==1) QSort(a,8,8,&SortTrace);
    else (*records)(a,8,width,&SortTrace,tmp);
  } catch {
    caught=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (sp!=GetRSP || top!=Fs->last_except) return FALSE;
  if (stop) {
    if (sf_calls!=stop || caught!='SortStop') return FALSE;
  } else if (sf_calls!=sizeof(pairs) || caught) return FALSE;
  if (MemCmp(pairs,sf_trace,sf_calls)) return FALSE;
  if (data[0]!=0xA5 || a[width*8]!=0xA5 || scratch[0]!=0xA5 ||
      tmp[2*width]!=0xA5) return FALSE;
  for (i=0;i<8;i++) {
    if (stop) id=partial[i]; else id=complete[i];
    if (a[i*width]!=keys[id] || a[i*width+1]!=id) return FALSE;
    if (mode>=2)
      for (j=2;j<width;j++)
        if (a[i*width+j]!=((id*17+j)&255)) return FALSE;
  }
  if (mode>=2) {
    // The last saved right record and pivot both hold record 5 at
    // comparison 15. Both hold record 7 after the last partition.
    if (stop) id=5; else id=7;
    if (tmp[0]!=keys[id] || tmp[1]!=id || MemCmp(tmp,tmp+width,width))
      return FALSE;
    for (j=2;j<width;j++)
      if (tmp[j]!=((id*17+j)&255)) return FALSE;
  }
  return TRUE;
}

U0 SortFrames()
{
  I64 bits=0,i;
  if (SortFramesCase(0,8)) bits|=1;
  if (SortFramesCase(1,8)) bits|=2;
  for (i=1;i<8;i++)
    if (SortFramesCase(2,i)) bits|=2<<i;
  if (SortFramesCase(2,9)) bits|=0x200;
  if (SortFramesCase(2,17)) bits|=0x400;
  if (SortDirection) bits|=0x800;
  if (SortUnwind(0)) bits|=0x1000;
  if (SortUnwind(1)) bits|=0x2000;
  for (i=10;i<=16;i++)
    if (!SortFramesCase(2,i)) break;
  if (i==17) bits|=0x4000;
  for (i=0;i<3;i++) {
    if (SortTraceCase(i,0)) bits|=0x8000<<i;
    if (SortTraceCase(i,15)) bits|=0x40000<<i;
  }
  for (i=3;i<7;i++) {
    if (SortTraceCase(i,0)) bits|=0x200000<<(i-3);
    if (SortTraceCase(i,15)) bits|=0x2000000<<(i-3);
  }
  for (i=18;i<=257;i++)
    if (!SortFramesCase(2,i)) break;
  if (i==258) bits|=0x20000000;
  if (SortTraceCase(7,0) && SortTraceCase(7,15)) bits|=0x40000000;
  "Sort frames %X %X %X %X DONE\n",bits,SortWordDir,SortRecordDir(TRUE),SortRecordDir(FALSE);
}

SortFrames;
