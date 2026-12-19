// Direct calls to Terry A. Davis's Kernel/Mem/MemPag.HC on a private heap.
U0 TaskPageProbe()
{
  I64 flags=GetRFlags,bits=0,i;
  U8 *stk=GetRSP,*arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  CMemBlk *head=&hc->next_mem_blk,*a,*b,*c;
  CMemUnused list[12];
  CMemBlk *(*alloc)(I64,CHeapCtrl *);
  U0 (*release)(CMemBlk *,CHeapCtrl *);
  alloc=&MemPagTaskAlloc;
  release=&MemPagTaskFree;
  BlkPoolAdd(bp,arena,32);
  for (i=0;i<12;i++) {
    list[i].next=&list[i+1];
    list[i].size=64;
  }
  list[0].size=list[1].size=24;
  list[11].size=128;
  list[11].next=NULL;
  hc->malloc_free_lst=list;
  CLI
  LBts(&hc->locked_flags,HClf_LOCKED);
  (*release)(NULL,hc);
  if (!(*alloc)(33,hc) && !hc->alloced_u8s && !bp->used_u8s &&
      hc->next_mem_blk==head && hc->malloc_free_lst==list) bits|=1;
  a=(*alloc)(3,hc);
  if (a==arena+29*MEM_PAG_SIZE && a->mb_signature==MBS_USED_SIGNATURE_VAL &&
      a->pags==3 && a->next==head && a->last==head &&
      hc->next_mem_blk==a && hc->last_mem_blk==a) bits|=2;
  if (hc->heap_hash[3]==&list[1] && list[1].next==list &&
      !list[0].next && hc->heap_hash[8]==&list[10] &&
      list[10].next==&list[9] && !list[2].next &&
      hc->malloc_free_lst==&list[11] && !hc->heap_hash[16]) bits|=4;
  b=(*alloc)(5,hc);
  c=(*alloc)(2,hc);
  if (a->next==b && b->last==a && b->next==c && c->last==b &&
      hc->alloced_u8s==10*MEM_PAG_SIZE && !hc->used_u8s &&
      hc->alloced_u8s==bp->used_u8s) bits|=8;
  (*release)(b,hc);
  if (b->mb_signature==MBS_UNUSED_SIGNATURE_VAL && bp->free_pag_hash[5]==b &&
      a->next==c && c->last==a && hc->alloced_u8s==5*MEM_PAG_SIZE) bits|=16;
  (*release)(a,hc);
  if (hc->next_mem_blk==c && hc->last_mem_blk==c && c->last==head) bits|=32;
  (*release)(c,hc);
  if (!hc->alloced_u8s && !bp->used_u8s && hc->next_mem_blk==head &&
      hc->last_mem_blk==head && !Bt(&bp->locked_flags,BPlf_LOCKED)) bits|=64;
  if (!(GetRFlags&0x200) && Bt(&hc->locked_flags,HClf_LOCKED) &&
      GetRSP==stk) bits|=128;
  LBtr(&hc->locked_flags,HClf_LOCKED);
  SetRFlags(flags);
  HeapCtrlDel(hc);
  Free(bp);
  Free(arena);
  "Task pages %X DONE\n",bits;
}

TaskPageProbe;
