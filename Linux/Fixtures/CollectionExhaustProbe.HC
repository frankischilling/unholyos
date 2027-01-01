// Keep the caller's heap available to catch failures in the destination heap.
U0 CollectionExhaustProbe()
{
  I64 bits=0,flags=GetRFlags;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  CQue *head=CAlloc(sizeof(CQue));
  U8 **node=CAlloc(sizeof(U8 *));
  CFifoU8 *f;
  CFifoI64 *g;
  CArcCompress *arc=CompressBuf("abc",3);
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE),*data;
  QueInit(head);

  try {
    LinkedLstCopy(node,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=1;
    Fs->catch_except=TRUE;
  }
  try {
    QueCopy(head,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=2;
    Fs->catch_except=TRUE;
  }
  try {
    FifoU8New(8,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=4;
    Fs->catch_except=TRUE;
  }
  try {
    FifoI64New(8,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=8;
    Fs->catch_except=TRUE;
  }
  try {
    HashTableNew(8,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=16;
    Fs->catch_except=TRUE;
  }
  try {
    CompressBuf("abc",3,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=32;
    Fs->catch_except=TRUE;
  }
  try {
    ExpandBuf(arc,hc);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=64;
    Fs->catch_except=TRUE;
  }
  if (!LinkedLstCopy(NULL,hc) && !*node && head->next==head && head->last==head)
    bits|=128;
  if (!Bt(&hc->locked_flags,HClf_LOCKED) && !Bt(&bp->locked_flags,BPlf_LOCKED) &&
      !((GetRFlags^flags)&0x200) && !hc->used_u8s)
    bits|=256;
  f=FifoU8New(0);
  if (f) {
    if (f->buf && f->mask==-1 && !f->in_ptr && !f->out_ptr)
      bits|=512;
    FifoU8Del(f);
  }
  g=FifoI64New(0);
  if (g) {
    if (g->buf && g->mask==-1 && !g->in_ptr && !g->out_ptr)
      bits|=1024;
    FifoI64Del(g);
  }
  // The private pool can hold the result but not the decoder's dictionary.
  BlkPoolAdd(bp,arena,32);
  data=ExpandBuf(arc,hc);
  if (data && MHeapCtrl(data)==hc && !StrCmp(data,"abc") &&
      arc->compression_type==CT_7_BIT)
    bits|=2048;
  Free(data);
  Free(arc);
  Free(node);
  Free(head);
  HeapCtrlDel(hc);
  Free(bp);
  Free(arena);
  "Collection exhaustion %X DONE\n",bits;
}

U0 PartialCollectionProbe()
{
  // The pool holds each header or first node. The next request needs 64 KiB.
  I64 bits=0,hdr=sizeof(CMemUsed);
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  U8 **node=CAlloc(sizeof(U8 *)),*big=CAlloc(65536);
  CQue *head=CAlloc(sizeof(CQue)),*tail=CAlloc(65536);
  *node=big;
  QueInit(head);
  QueIns(tail,head);
  BlkPoolAdd(bp,arena,32);
  try {
    LinkedLstCopy(node,hc);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==8+hdr) bits|=1;
    Fs->catch_except=TRUE;
  }
  try {
    QueCopy(head,hc);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==24+2*hdr) bits|=2;
    Fs->catch_except=TRUE;
  }
  try {
    FifoU8New(65536,hc);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==56+3*hdr) bits|=4;
    Fs->catch_except=TRUE;
  }
  try {
    FifoI64New(8192,hc);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==88+4*hdr) bits|=8;
    Fs->catch_except=TRUE;
  }
  try {
    HashTableNew(8192,hc);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==120+5*hdr) bits|=16;
    Fs->catch_except=TRUE;
  }
  if (*node==big && head->next==tail && tail->last==head && head->last==tail && tail->next==head)
    bits|=32;
  if (!Bt(&hc->locked_flags,HClf_LOCKED) && !Bt(&bp->locked_flags,BPlf_LOCKED))
    bits|=64;
  Free(head);
  Free(tail);
  Free(big);
  Free(node);
  HeapCtrlDel(hc);
  Free(bp);
  Free(arena);
  "Partial collections %X DONE\n",bits;
}

CollectionExhaustProbe;
PartialCollectionProbe;
