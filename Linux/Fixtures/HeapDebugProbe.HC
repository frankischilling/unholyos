// Check the two headers in Terry A. Davis's Kernel/Mem/MAllocFree.HC.
asm {
  IMPORT _MALLOC,_FREE;
_HEAP_DBG_ALLOC::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _HEAP_DBG_INNER
_HEAP_DBG_OUTER_RET::
  POP RBP
  RET1 8
_HEAP_DBG_INNER::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  PUSH 40
  CALL _MALLOC
_HEAP_DBG_ALLOC_RET::
  POP RBP
  RET1 8
_HEAP_DBG_FREE::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _HEAP_DBG_RELEASE
_HEAP_DBG_FREE_OUTER_RET::
  POP RBP
  RET1 8
_HEAP_DBG_RELEASE::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _FREE
_HEAP_DBG_FREE_RET::
  POP RBP
  RET1 8
}
_extern _HEAP_DBG_ALLOC U8 *HeapDbgAlloc(CHeapCtrl *hc);
_extern _HEAP_DBG_FREE U0 HeapDbgFree(U8 *ptr);
_extern _HEAP_DBG_OUTER_RET U0 HeapDbgOuterRet();
_extern _HEAP_DBG_ALLOC_RET U0 HeapDbgAllocRet();
_extern _HEAP_DBG_FREE_RET U0 HeapDbgFreeRet();
_extern _HEAP_DBG_FREE_OUTER_RET U0 HeapDbgFreeOuterRet();

U0 HeapDebugProbe()
{
  I64 bits=0,bytes=sizeof(CMemUsed)+40;
  CHeapCtrl *hc=HeapCtrlInit(,Fs,sys_code_bp);
  CMemUsed *head=(&hc->next_um)(U8 *)-offset(CMemUsed.next),*a,*b,*c;
  CMemUnused *unused;
  U8 *one,*two,*three,*aligned;
  CHashTable *table;
#if _CFG_HEAP_DBG
  // Both assembly wrappers use this task's stack. The parent can lie
  // above mem_heap_limit when the task has a separate data pool.
  U8 *alloc_ret=NULL,*free_ret=NULL;
  if (GetRBP<mem_heap_limit) {
    alloc_ret=&HeapDbgOuterRet;
    free_ret=&HeapDbgFreeOuterRet;
  }
#endif

  if (sys_heap_dbg==_CFG_HEAP_DBG && offset(CMemUsed.start)==sizeof(CMemUsed) &&
      offset(CMemUsed.caller1)==8 && offset(CMemUsed.hc)==0)
    bits|=1;
  if (hc->next_um==head && hc->last_um==head && HeapCtrlWalk(hc))
    bits|=2;
  one=HeapDbgAlloc(hc);
  two=HeapDbgAlloc(hc);
  three=HeapDbgAlloc(hc);
  a=one-sizeof(CMemUsed);
  b=two-sizeof(CMemUsed);
  c=three-sizeof(CMemUsed);
  if (MHeapCtrl(one)==hc && MSize(two)==40 && MSize2(three)==bytes &&
      hc->used_u8s==3*bytes)
    bits|=4;
#if _CFG_HEAP_DBG
  if (sizeof(CMemUsed)==48 && sizeof(CMemUnused)==40 &&
      offset(CMemUsed.next)==24 && offset(CMemUnused.next)==24 &&
      offset(CMemUnused.size)==32 && offset(CMemUsed.size)==40)
    bits|=8;
  if (hc->next_um==a && hc->last_um==c && a->last==head && a->next==b &&
      b->last==a && b->next==c && c->last==b && c->next==head)
    bits|=16;
  if (b->caller1==&HeapDbgAllocRet && b->caller2==alloc_ret)
    bits|=32;
#else
  if (sizeof(CMemUsed)==16 && sizeof(CMemUnused)==16 &&
      offset(CMemUsed.next)==8 && !offset(CMemUnused.next) &&
      offset(CMemUnused.size)==8 && offset(CMemUsed.size)==8)
    bits|=8;
  if (hc->next_um==head && hc->last_um==head)
    bits|=16;
  if (a->hc==hc && b->hc==hc && c->hc==hc)
    bits|=32;
#endif

  HeapDbgFree(two);
  unused=hc->heap_hash[bytes>>3];
  if (unused==b && unused->size==bytes && hc->used_u8s==2*bytes)
    bits|=64;
#if _CFG_HEAP_DBG
  if (a->next==c && c->last==a && unused->hc==hc &&
      unused->caller1==&HeapDbgFreeRet && unused->caller2==free_ret)
    bits|=128;
  hc->next_um=&bits;
  if (!HeapCtrlWalk(hc) && !Bt(&hc->locked_flags,HClf_LOCKED))
    bits|=256;
  hc->next_um=a;
#else
  if (!unused->next)
    bits|=128;
  if (HeapCtrlWalk(hc))
    bits|=256;
#endif
  if (HeapDbgAlloc(hc)==two && HeapCtrlWalk(hc))
    bits|=512;
  Free(one);
  Free(two);
  Free(three);
  if (hc->next_um==head && hc->last_um==head && !hc->used_u8s)
    bits|=1024;
  aligned=MAllocAligned(8192,64,hc,3);
  if ((aligned&63)==3 && MHeapCtrl(aligned)==hc && MSize(aligned)>=8192 &&
      HeapCtrlWalk(hc))
    bits|=2048;
  Free(aligned);
  table=HashTableNew(16,hc);
  if (HeapCtrlWalk(hc) && MHeapCtrl(table)==hc && MHeapCtrl(table->body)==hc)
    bits|=4096;
  HashTableDel(table);
  if (!hc->used_u8s && hc->next_um==head && hc->last_um==head && HeapCtrlWalk(hc))
    bits|=8192;
  HeapCtrlDel(hc);
  if (HeapCtrlWalk(Fs->code_heap) && HeapCtrlWalk(Fs->data_heap))
    bits|=16384;
  "Heap headers %d %d %d %X DONE\n",sys_heap_dbg,sizeof(CMemUsed),sizeof(CMemUnused),bits;
}

HeapDebugProbe;
