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

CollectionExhaustProbe;
