_extern _MHEAP_CTRL CHeapCtrl *HeapHelpersOwner(U8 *addr);

U0 HeapHelpersProbe()
{
  I64 bits=0,i;
  U8 *src=AMAlloc(27),*copy=NULL,*local=NULL;
  U8 *clear=CAllocAligned(43,128),*offset_buf,*large_offset;
  offset_buf=MAllocAligned(31,64,Fs->code_heap,5);
  large_offset=MAllocAligned(31,64,,69);
  if (src && HeapHelpersOwner(src)==adam_task->data_heap) {
    bits|=1;
    for (i=0;i<MSize(src);i++)
      src[i]=0xA4^i;
    copy=AMAllocIdent(src);
    if (copy && copy!=src && HeapHelpersOwner(copy)==adam_task->data_heap &&
        !MemCmp(src,copy,MSize(src)))
      bits|=2;
    local=MAllocIdent(src);
    if (local && local!=src && HeapHelpersOwner(local)==Fs->data_heap &&
        !MemCmp(src,local,MSize(src)) && !AMAllocIdent(NULL) && !MAllocIdent(NULL))
      bits|=4;
  }
  if (clear && !(clear(U64)&127) && HeapHelpersOwner(clear)==Fs->data_heap) {
    for (i=0;i<43 && !clear[i];i++);
    if (i==43)
      bits|=8;
  }
  if (offset_buf && (offset_buf(U64)&63)==5 &&
      HeapHelpersOwner(offset_buf)==Fs->code_heap) {
    bits|=16;
    if (offset_buf(I64 *)[-1]<0 && MSize(offset_buf)==112 && MSize2(offset_buf)==128)
      bits|=32;
  }
  if (large_offset && (large_offset(U64)&63)==5 &&
      HeapHelpersOwner(large_offset)==Fs->data_heap && MSize(large_offset)==176)
    bits|=64;
  Free(large_offset);
  Free(offset_buf);
  Free(clear);
  Free(local);
  Free(copy);
  Free(src);
  "Heap helpers %X\n",bits;
  "Heap helpers done\n";
}

HeapHelpersProbe;
