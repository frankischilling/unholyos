// Exercise the original task and heap inspection implementation.
#include "/Adam/AMem.HC"

Bool AdamMemOutProbe()
{
  I64 result=0,flags=GetRFlags,before=TaskMemUsed;
  I64 adam_before=TaskMemUsed(adam_task);
  I64 size=MaxI64(Fs->data_heap->bp->alloced_u8s,
                  adam_task->data_heap->bp->alloced_u8s)+1;
  U8 *ptr;
  try {
    ptr=MAlloc(size);
    Free(ptr);
  } catch {
    if (Fs->except_ch=='OutMem') result|=1;
    Fs->catch_except=TRUE;
  }
  try {
    ptr=CAlloc(size);
    Free(ptr);
  } catch {
    if (Fs->except_ch=='OutMem') result|=2;
    Fs->catch_except=TRUE;
  }
  try {
    ptr=AMAlloc(size);
    Free(ptr);
  } catch {
    if (Fs->except_ch=='OutMem') result|=4;
    Fs->catch_except=TRUE;
  }
  try {
    ptr=ACAlloc(size);
    Free(ptr);
  } catch {
    if (Fs->except_ch=='OutMem') result|=8;
    Fs->catch_except=TRUE;
  }
  ptr=CAlloc(16);
  if (!ptr || ptr(I64 *)[0] || ptr(I64 *)[1])
    result=0;
  Free(ptr);
  return result==15 && !((GetRFlags^flags)&0x200) &&
      !Bt(&Fs->data_heap->locked_flags,HClf_LOCKED) &&
      !Bt(&adam_task->data_heap->locked_flags,HClf_LOCKED) &&
      TaskMemUsed==before && TaskMemUsed(adam_task)==adam_before;
}

U0 AdamMemProbe()
{
  I64 res=0,before,alloced,flags;
  CHeapCtrl *hc=Fs->data_heap;
  U8 *small,*large;
  I64 unused_size=16,used_size=16;
#if _CFG_HEAP_DBG
  unused_size=40;
  used_size=48;
#endif
  if (sizeof(CMemUnused)==unused_size && sizeof(CMemUsed)==used_size &&
      sizeof(CMemBlk)==24 && sizeof(CHeapCtrl)==0x460 &&
      offset(CHeapCtrl.heap_hash)==0x60 &&
      offset(CMemBlk.pags)==20 && offset(CMemUsed.start)==used_size) res|=1;
  before=TaskMemUsed;
  alloced=TaskMemAlloced;
  if (before>0 && alloced>=before &&
      TaskMemUsed(Fs,TRUE)==before && TaskMemAlloced(Fs,TRUE)==alloced &&
      !TaskMemUsed(INVALID_PTR) && !TaskMemAlloced(INVALID_PTR)) res|=2;
  small=MAlloc(40);
  large=MAlloc(4096);
  if (small && large) {
    if (TaskMemUsed==before+MSize2(small)+MSize2(large) &&
        TaskMemAlloced>=alloced) res|=4;
    if (IsInHeap(small) && IsInHeap(large,Fs,FALSE) &&
        IsInHeapCtrl(small,hc) && IsInHeapCtrl(large,hc,FALSE) &&
        !IsInHeapCtrl(NULL,hc) && !IsInHeap(INVALID_PTR) &&
        !IsInHeap(small,INVALID_PTR)) res|=8;
    if (HeapWalk && HeapCtrlWalk(hc)) res|=16;
    flags=GetRFlags;
    if (IsInHeapCtrl(small,hc) && HeapCtrlWalk(hc) &&
        !Bt(&hc->locked_flags,HClf_LOCKED) &&
        !((GetRFlags^flags)&0x200)) res|=32;
    Free(small); small=NULL;
    Free(large); large=NULL;
    if (TaskMemUsed==before && HeapWalk) res|=64;
  }
  Free(small); Free(large);
  if (!HeapWalk(INVALID_PTR) && !HeapRep(Fs) && !HeapRep(NULL)) res|=128;
  // The unlocked traversal must not release a lock held by its caller.
  flags=GetRFlags;
  PUSHFD
  CLI
  if (!LBts(&hc->locked_flags,HClf_LOCKED)) {
    if (IsInHeapCtrl(hc->next_mem_blk,hc,FALSE) &&
        Bt(&hc->locked_flags,HClf_LOCKED)) res|=256;
    LBtr(&hc->locked_flags,HClf_LOCKED);
  }
  POPFD
  if (!((GetRFlags^flags)&0x200) && HeapWalk) res|=512;
  before=TaskMemUsed;
  small=MAlloc(48,Fs->code_heap);
  large=MAlloc(4096,Fs->data_heap);
  if (small && large &&
      TaskMemUsed==before+MSize2(small)+MSize2(large) &&
      IsInHeapCtrl(small,Fs->code_heap) && IsInHeapCtrl(large,Fs->data_heap) &&
      IsInHeap(small) && IsInHeap(large) && HeapWalk &&
      (Fs->code_heap==Fs->data_heap ||
       !IsInHeapCtrl(small,Fs->data_heap) && !IsInHeapCtrl(large,Fs->code_heap)))
    res|=1024;
  Free(small); Free(large);
  if (TaskMemUsed==before && HeapWalk) res|=2048;
  if (AdamMemOutProbe) res|=4096;
  "Adam memory %X\n",res;
}

AdamMemProbe;
