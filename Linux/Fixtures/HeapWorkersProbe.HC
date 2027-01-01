// Keep one live block per CPU until the parent has checked the shared list.
CHeapCtrl *hw_heap;
I64 hw_ready,hw_count;
Bool hw_stress;
U8 *hw_keep[4];

I64 HeapWorker(I64 cpu)
{
  I64 i,j,size,sum=0,deadline=cnts.jiffies+5000;
  U8 *p[16];

  LBts(&hw_ready,cpu);
  while (hw_ready!=(1<<hw_count)-1) {
    if (cnts.jiffies>deadline)
      return 0;
    Yield;
  }
  if (Gs->num!=cpu)
    return 0;
  if (!hw_stress) {
    hw_keep[cpu]=MAlloc(40+8*cpu,hw_heap);
    return MHeapCtrl(hw_keep[cpu])==hw_heap;
  }
  for (i=0;i<64;i++) {
    for (j=0;j<16;j++) {
      size=16+j*8+(i&7);
      if (j==15)
        size+=2048;
      p[j]=MAlloc(size,hw_heap);
      p[j][0]=cpu;
      p[j][size-1]=i+j;
    }
    for (j=15;j>=0;j--) {
      size=16+j*8+(i&7);
      if (j==15)
        size+=2048;
      if (p[j][0]==cpu && p[j][size-1]==i+j &&
          MHeapCtrl(p[j])==hw_heap && MSize(p[j])>=size)
        sum++;
      Free(p[j]);
    }
  }
  return sum==1024;
}

Bool HeapWave(Bool stress)
{
  CJob *jobs[4];
  I64 i,good=0;
  hw_stress=stress;
  hw_ready=0;
  for (i=1;i<hw_count;i++)
    jobs[i]=JobQue(&HeapWorker,i,i,0);
  good=HeapWorker(0);
  for (i=1;i<hw_count;i++)
    good+=JobResGet(jobs[i]);
  return good==hw_count;
}

U0 HeapWorkersProbe()
{
  CMemUsed *head;
  I64 i,total=0,mask=0,drift;

  hw_heap=HeapCtrlInit(,Fs,sys_code_bp);
  head=(&hw_heap->next_um)(U8 *)-offset(CMemUsed.next);
  hw_count=mp_cnt;
  if (hw_count>4)
    hw_count=4;
  MemSet(hw_keep,0,sizeof(hw_keep));
  for (i=0;i<hw_count;i++)
    total+=sizeof(CMemUsed)+40+i*8;
  if (HeapWave(FALSE) && hw_heap->used_u8s==total && HeapCtrlWalk(hw_heap))
    mask|=1;
  if (HeapWave(TRUE))
    mask|=2;
  // TempleOS subtracts before taking the heap lock in _FREE.
  drift=hw_heap->used_u8s-total;
  if (!Bt(&hw_heap->locked_flags,HClf_LOCKED) && HeapCtrlWalk(hw_heap))
    mask|=4;
  for (i=0;i<hw_count;i++)
    Free(hw_keep[i]);
  if (hw_heap->used_u8s==drift && hw_heap->next_um==head && hw_heap->last_um==head &&
      HeapCtrlWalk(hw_heap))
    mask|=8;
  HeapCtrlDel(hw_heap);
  "Heap workers %d %X DONE\nHeap counter drift %d\n",hw_count,mask,drift;
}

HeapWorkersProbe;
