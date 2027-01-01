// Capture Terry A. Davis's _FREE and _MALLOC results before HolyC reuses
// the scratch registers. Both blocks come from a private heap.
asm {
_HEAP_RECYCLE::
  PUSH RBP
  MOV RBP,RSP
  PUSH RDI
  MOV RDI,U64 SF_ARG3[RBP]
  PUSH U64 SF_ARG1[RBP]
  CALL _FREE
  MOV U64 [RDI],RAX
  MOV U64 8[RDI],RBX
  MOV U64 16[RDI],RDX
  PUSH U64 SF_ARG2[RBP]
  PUSH 39
  CALL _MALLOC
  MOV U64 24[RDI],RAX
  MOV U64 32[RDI],RBX
  MOV U64 40[RDI],RCX
  MOV U64 48[RDI],RDX
  POP RDI
  POP RBP
  RET1 24
}
_extern _HEAP_RECYCLE U8 *HeapRecycle(U8 *p,CHeapCtrl *hc,I64 *regs);

I64 HeapBoundaries(CHeapCtrl *hc)
{
  // The last hash bucket and the first whole-page request differ by one byte.
  I64 i,bits=0,limit=MEM_HEAP_HASH_SIZE-8-sizeof(CMemUsed);
  U8 *a[24],*p,*q,*base;
  CMemBlk *blk;
  for (i=0;i<24;i++) {
    if (i&1) a[i]=CAlloc(limit,hc);
    else a[i]=MAlloc(limit,hc);
    MemSet(a[i],i+1,limit);
  }
  blk=hc->next_mem_blk;
  if (blk==hc->last_mem_blk && blk==hc->last_mergable &&
      blk->pags==67 && hc->alloced_u8s==67*MEM_PAG_SIZE) bits|=1;
  if (hc->used_u8s==24*(MEM_HEAP_HASH_SIZE-8) && hc->bp->used_u8s==hc->alloced_u8s) bits|=2;
  for (i=0;i<24;i++) {
    if (*a[i]!=i+1 || a[i][limit-1]!=i+1 || MSize(a[i])!=limit) throw('Heap');
    Free(a[i]);
  }
  p=CAlloc(limit,hc);
  if (p==a[23] && !*p && !p[limit-1]) bits|=4;
  Free(p);
  p=MAlloc(limit+1,hc);
  if (MSize2(p)==3*MEM_PAG_SIZE-sizeof(CMemBlk) && MSize2(p)==hc->used_u8s &&
      hc->last_mem_blk->pags==3 && hc->last_mem_blk->last==blk) bits|=8;
  Free(p);
  q=CAlloc(limit+1,hc);
  if (p==q && !*q && !q[limit] && MHeapCtrl(q)==hc) bits|=16;
  Free(q);
  p=MAllocAligned(56,64,hc,5);
  base=p+p(I64 *)[-1];
  Free(p);
  q=MAlloc(136,hc);
  if (q==base && (p(U64)&63)==5 && MSize(q)==136) bits|=32;
  Free(q);
  if (!hc->used_u8s && hc->last_mem_blk==blk && hc->bp->free_pag_hash[3]) bits|=64;
  p=AMAlloc(-sizeof(CMemUsed)-7);
  if (!MSize(p) && MHeapCtrl(p)==adam_task->data_heap) bits|=128;
  Free(p);
  return bits;
}

U0 HeapReuse()
{
  I64 i,j,bits=0,regs[7],start,ticks[9],flags=GetRFlags;
  U8 *arena=MAllocAligned(128*MEM_PAG_SIZE,MEM_PAG_SIZE),*a,*b,*p;
  CBlkPool *bp=arena;
  CHeapCtrl *hc;
  BlkPoolInit(bp,128);
  hc=HeapCtrlInit(,Fs,bp);
  a=MAlloc(39,hc);
  b=MAlloc(39,hc);
  Free(b);
  p=HeapRecycle(a,hc,regs);
  if (regs[0]==sizeof(CMemUsed)+40 && regs[1]==b-sizeof(CMemUsed) && regs[2]==hc)
    bits|=1;
  if (p==a && regs[3]==a && !regs[4] && regs[6]==hc)
    bits|=2;
  if ((regs[5]==b-sizeof(CMemUsed) && !sys_heap_init_flag) ||
      (!regs[5] && sys_heap_init_flag))
    bits|=4;
  if (MHeapCtrl(p)==hc && MSize(p)==40 && MSize2(p)==hc->used_u8s)
    bits|=8;
  Free(p);
  try {
    for (i=-sizeof(CMemUsed)-7;i<=0;i++) {
      p=MAlloc(i,hc);
      j=MSize2(p);
      Free(p);
      if (j!=sizeof(CMemUsed)) break;
    }
    if (i==1) bits|=16;
  } catch
    Fs->catch_except=TRUE;
  for (i=0;i<9;i++) {
    start=GetTSC;
    for (j=0;j<100000;j++)
      Free(MAlloc(39,hc));
    ticks[i]=GetTSC-start;
  }
  if (!hc->used_u8s && hc->alloced_u8s==16*MEM_PAG_SIZE &&
      hc->last_mem_blk==hc->next_mem_blk &&
      !Bt(&hc->locked_flags,HClf_LOCKED) && !((GetRFlags^flags)&0x200))
    bits|=32;
  I64 edges=HeapBoundaries(hc);
  HeapCtrlDel(hc);
  if (!bp->used_u8s && !Bt(&bp->locked_flags,BPlf_LOCKED))
    bits|=64;
  Free(arena);
  for (i=0;i<9;i++)
    "Heap clocks %d %d\n",i,ticks[i];
  "Heap reuse %X %X DONE\n",bits,edges;
}
HeapReuse;
