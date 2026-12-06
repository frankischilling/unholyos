I64 PagePoolSmallProbe()
{
  I64 checks=0,cnt=16,expected,saved_flags=GetRFlags;
  U8 *arena=MAllocAligned((cnt+2)*MEM_PAG_SIZE,MEM_PAG_SIZE),*free_start;
  U8 *extra=MAllocAligned(9*MEM_PAG_SIZE,MEM_PAG_SIZE);
  CBlkPool *bp=arena+8;
  CMemBlk *block,*again;
  U8 init_flag=sys_mem_init_flag,init_val=sys_mem_init_val;

  BlkPoolInit(bp,cnt);
  free_start=(bp(U8 *)+sizeof(CBlkPool)+MEM_PAG_SIZE-1)&~(MEM_PAG_SIZE-1);
  expected=(bp(U8 *)+cnt*MEM_PAG_SIZE-free_start)>>MEM_PAG_BITS;
  if (bp->alloced_u8s==cnt*MEM_PAG_SIZE && !bp->used_u8s &&
      bp->mem_free_lst==free_start && bp->mem_free_lst->pags==expected &&
      bp->mem_free_lst->mb_signature==MBS_UNUSED_SIGNATURE_VAL)
    checks|=1;

  CLI
  sys_mem_init_flag=TRUE;
  sys_mem_init_val=0xA5;
  BlkPoolAdd(bp,extra,9);
  sys_mem_init_flag=init_flag;
  sys_mem_init_val=init_val;
  if (!(GetRFlags&0x200) && !Bt(&bp->locked_flags,BPlf_LOCKED))
    checks|=2;
  SetRFlags(saved_flags);
  if (bp->mem_free_lst==extra && bp->mem_free_lst->next==free_start &&
      bp->alloced_u8s==(cnt+9)*MEM_PAG_SIZE &&
      extra[sizeof(CMemBlk)]==0xA5 && extra[9*MEM_PAG_SIZE-1]==0xA5)
    checks|=4;

  block=MemPagAlloc(3,bp);
  if (block==extra+6*MEM_PAG_SIZE && block->pags==3 &&
      bp->mem_free_lst->pags==6 && bp->used_u8s==3*MEM_PAG_SIZE)
    checks|=8;
  MemPagFree(NULL,bp);
  MemPagFree(block,bp);
  if (!bp->used_u8s && bp->free_pag_hash[3]==block &&
      block->mb_signature==MBS_UNUSED_SIGNATURE_VAL && !block->next)
    checks|=16;
  again=MemPagAlloc(3,bp);
  if (again==block && !bp->free_pag_hash[3])
    checks|=32;
  MemPagFree(again,bp);
  block=MemPagAlloc(6,bp);
  if (block==extra && bp->mem_free_lst==free_start)
    checks|=64;
  MemPagFree(block,bp);

  CLI
  expected=sys_code_bp->used_u8s;
  block=MemPagAlloc(2);
  if (block) {
    Bool charged=sys_code_bp->used_u8s==expected+(block->pags<<MEM_PAG_BITS);
    MemPagFree(block);
    if (charged && sys_code_bp->used_u8s==expected && !(GetRFlags&0x200))
      checks|=128;
  }
  SetRFlags(saved_flags);
  Free(extra);
  Free(arena);
  return checks;
}

I64 PagePoolLargeProbe()
{
  I64 checks=0,spent,sz=1100;
  U8 *arena=MAllocAligned(sz*MEM_PAG_SIZE,MEM_PAG_SIZE);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CMemBlk *small,*large,*saved,*reused;
  BlkPoolAdd(bp,arena,sz);
  small=MemPagAlloc(MEM_FREE_PAG_HASH_SIZE,bp);
  large=MemPagAlloc(500,bp);
  if (small && large && small->pags==258 && large->pags==514 &&
      small==arena+(sz-258)*MEM_PAG_SIZE &&
      large==arena+(sz-258-514)*MEM_PAG_SIZE &&
      bp->used_u8s==(258+514)*MEM_PAG_SIZE)
    checks|=1;
  if (small && large) {
    MemPagFree(large,bp);
    spent=bp->used_u8s;
    if (bp->free_pag_hash2[9]==large && spent==258*MEM_PAG_SIZE)
      checks|=2;
    saved=bp->mem_free_lst;
    bp->mem_free_lst=NULL;
    if (!MemPagAlloc(1,bp) && bp->free_pag_hash2[9]==large && bp->used_u8s==spent)
      checks|=4;
    reused=MemPagAlloc(MEM_FREE_PAG_HASH_SIZE,bp);
    if (reused==large && reused->pags==514 && !bp->free_pag_hash2[9] &&
        bp->used_u8s==(258+514)*MEM_PAG_SIZE)
      checks|=8;
    MemPagFree(reused,bp);
    bp->mem_free_lst=saved;
    MemPagFree(small,bp);
    reused=MemPagAlloc(MEM_FREE_PAG_HASH_SIZE,bp);
    if (reused==small && bp->used_u8s==258*MEM_PAG_SIZE)
      checks|=16;
    MemPagFree(reused,bp);
    if (!bp->used_u8s && !Bt(&bp->locked_flags,BPlf_LOCKED))
      checks|=32;
  }
  Free(bp);
  Free(arena);
  return checks;
}

I64 PagePoolHeapProbe()
{
  I64 checks=0;
  U8 *arena=MAllocAligned(256*MEM_PAG_SIZE,MEM_PAG_SIZE),*one,*two;
  CBlkPool *bp=arena;
  CHeapCtrl *hc,*supplied=CAlloc(sizeof(CHeapCtrl));
  BlkPoolInit(bp,256);
  hc=HeapCtrlInit(,,bp);
  if (hc && hc->bp==bp && !hc->mem_task && !hc->used_u8s &&
      hc->hc_signature==HEAP_CTRL_SIGNATURE_VAL &&
      hc->next_mem_blk==&hc->next_mem_blk && hc->last_mem_blk==hc->next_mem_blk)
    checks|=1;

  supplied->used_u8s=47;
  supplied->last_mergable=1;
  if (HeapCtrlInit(supplied,Fs,bp)==supplied && supplied->bp==bp &&
      supplied->mem_task==Fs && supplied->used_u8s==47 &&
      !supplied->last_mergable && supplied->hc_signature==HEAP_CTRL_SIGNATURE_VAL)
    checks|=2;
  supplied->used_u8s=0;
  HeapCtrlDel(supplied);
  if (hc) {
    one=MAlloc(8192,hc);
    two=MAlloc(4096,hc);
    if (one && two && MHeapCtrl(one)==hc && MHeapCtrl(two)==hc &&
        hc->alloced_u8s==bp->used_u8s && bp->used_u8s>0)
      checks|=4;
    HeapCtrlDel(hc);
    if (!bp->used_u8s && !Bt(&bp->locked_flags,BPlf_LOCKED))
      checks|=8;
  }
  HeapCtrlDel(NULL);
  Free(arena);
  return checks;
}

U0 PagePoolProbe()
{
  I64 small=PagePoolSmallProbe(),large=PagePoolLargeProbe(),heap=PagePoolHeapProbe();
  "Page pool %X %X %X DONE\n",small,large,heap;
}
PagePoolProbe;
