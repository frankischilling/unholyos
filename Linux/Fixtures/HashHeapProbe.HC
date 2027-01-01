// Force failures in a private pool. Restore the task heap before handling them.
U0 HashHeapProbe()
{
  CTask *task=CAlloc(sizeof(CTask));
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*save=Fs->data_heap;
  CHashTable *table=HashTableNew(16);
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE);
  U8 *lst=CAlloc(65544),*big=lst+4;
  CHashGeneric *entry;
  CHashDefineStr *def;
  I64 bits=0,used;
  task->addr=task;
  task->task_signature=Fs->task_signature;
  task->data_heap=hc;
  task->hash_table=table;
  MemCpy(lst,"one",3);
  MemSet(big,'b',65536);
  try {
    HashGenericAdd("e",HTT_MODULE,1,2,3,task);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=1;
    Fs->catch_except=TRUE;
  }
  try {
    FramePtrAdd("f",7,task);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=2;
    Fs->catch_except=TRUE;
  }
  if (!hc->used_u8s && !FramePtr("f",task) && !HashFind("e",table,HTT_MODULE))
    bits|=4;
  BlkPoolAdd(bp,arena,32);
  try {
    HashGenericAdd(big,HTT_MODULE,1,2,3,task);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==48+sizeof(CMemUsed)) bits|=8;
    Fs->catch_except=TRUE;
  }
  try {
    FramePtrAdd(big,7,task);
  } catch {
    if (Fs->except_ch=='OutMem' && hc->used_u8s==96+2*sizeof(CMemUsed)) bits|=16;
    Fs->catch_except=TRUE;
  }
  entry=HashGenericAdd("e",HTT_MODULE,11,22,33,task);
  if (entry && entry==HashFind("e",table,HTT_MODULE) && entry->user_data0==11 &&
      entry->user_data1==22 && entry->user_data2==33 && MHeapCtrl(entry)==hc &&
      MHeapCtrl(entry->str)==hc && !HashFind(big,table,HTT_MODULE|HTT_FRAME_PTR))
    bits|=32;
  if (FramePtrAdd("f",7,task) && FramePtrSet("f",9,task)==7 &&
      FramePtrDel("f",task)==9 && !FramePtr("f",task))
    bits|=64;
  used=hc->used_u8s;
  try {
    Fs->data_heap=hc;
    HashLstAdd(lst,HTT_FRAME_PTR,table);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && hc->used_u8s==used+104+3*sizeof(CMemUsed)) bits|=128;
    Fs->catch_except=TRUE;
  }
  if ((entry=HashFind("one",table,HTT_FRAME_PTR)) && !entry->user_data0 &&
      MHeapCtrl(entry)==hc && MHeapCtrl(entry->str)==hc)
    bits|=256;
  def=DefineLstLoad("HASH_HEAP_LIST",lst);
  used=hc->used_u8s;
  try {
    Fs->data_heap=hc;
    HashDefineLstAdd("HASH_HEAP_LIST",HTT_KEYWORD,table);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && hc->used_u8s==used+104+3*sizeof(CMemUsed)) bits|=512;
    Fs->catch_except=TRUE;
  }
  Free(def->sub_idx);
  HashRemDel(def,Fs->hash_table);
  if (HashFind("one",table,HTT_KEYWORD) && !HashFind(big,table,HTT_KEYWORD|HTT_FRAME_PTR))
    bits|=1024;
  try {
    Fs->data_heap=hc;
    DefineLoad("HASH_HEAP_TEXT",big);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem') bits|=2048;
    Fs->catch_except=TRUE;
  }
  try {
    Fs->data_heap=hc;
    DefineLstLoad("HASH_HEAP_BAD",lst);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem') bits|=4096;
    Fs->catch_except=TRUE;
  }
  if (!HashFind("HASH_HEAP_TEXT",Fs->hash_table,HTT_DEFINE_STR) &&
      !HashFind("HASH_HEAP_BAD",Fs->hash_table,HTT_DEFINE_STR) &&
      !Bt(&hc->locked_flags,HClf_LOCKED) && !Bt(&bp->locked_flags,BPlf_LOCKED))
    bits|=8192;
  HashTableDel(table);
  HeapCtrlDel(hc);
  Free(task);
  Free(bp);
  Free(arena);
  Free(lst);
  "Hash heap %X DONE\n",bits;
}

HashHeapProbe;
