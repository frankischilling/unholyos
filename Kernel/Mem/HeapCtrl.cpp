#include "../KernelB.hpp"

extern "C" uint8_t *ACAllocOrThrowCpp(size_t size);

static CHeapCtrl *HeapCtrlInit(CHeapCtrl *hc,CTask *task,CBlkPool *bp)
{
  if (!hc)
    return nullptr;

  hc->hc_signature = HEAP_CTRL_SIGNATURE_VAL;
  hc->mem_task = task;
  hc->bp = bp;
  QueInit(hc->next_mem_blk, hc->last_mem_blk);
  hc->last_mergable=nullptr;
  hc->next_um = hc->last_um = reinterpret_cast<CMemUsed *>(
      reinterpret_cast<uintptr_t>(&hc->next_um) - sizeof(void *));
  return hc;
}

CHeapCtrl *HeapCtrlInit(CTask *task,CBlkPool *bp)
{
  auto *hc=reinterpret_cast<CHeapCtrl *>(CAlloc(sizeof(CHeapCtrl),adam_task->data_heap));
  return HeapCtrlInit(hc,task,bp);
}

extern "C" CHeapCtrl *HeapCtrlInitCpp(CHeapCtrl *hc,CTask *task,CBlkPool *bp)
{
  if (!hc)
    hc=reinterpret_cast<CHeapCtrl *>(ACAllocOrThrowCpp(sizeof(CHeapCtrl)));
  return HeapCtrlInit(hc,task,bp);
}

extern "C" void HeapCtrlDel(CHeapCtrl *hc)
{
  if (!hc)
    return;
  {
    CMemLock lock(hc->locked_flags);
    auto *head = reinterpret_cast<CMemBlk *>(&hc->next_mem_blk);
    while (hc->next_mem_blk != head)
      MemPagTaskFree(hc->next_mem_blk, hc);
  }
  Free(hc);
}
