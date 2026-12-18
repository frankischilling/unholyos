// Heap inspection entries in Terry A. Davis's Kernel/Mem/MAllocFree.HC.
asm {
_MEM_INSPECT::
  PUSH RBP
  MOV RBP,RSP
  PUSH RDI
  MOV RDI,U64 SF_ARG2[RBP]
  XOR EBX,EBX
  PUSH U64 SF_ARG1[RBP]
  CALL _MSIZE
  MOV U64 [RDI],RAX
  MOV U64 8[RDI],RBX
  XOR EBX,EBX
  PUSH U64 SF_ARG1[RBP]
  CALL _MSIZE2
  MOV U64 16[RDI],RAX
  MOV U64 24[RDI],RBX
  XOR EBX,EBX
  PUSH U64 SF_ARG1[RBP]
  CALL _MHEAP_CTRL
  MOV U64 32[RDI],RAX
  MOV U64 40[RDI],RBX
  POP RDI
  POP RBP
  RET1 16
}
_extern _MEM_INSPECT U0 MemInspect(U8 *p,I64 *a);

Bool HeapResults(U8 *p,U8 *base)
{
  I64 a[6];
  MemInspect(p,a);
  return a[0]==MSize(p) && a[2]==MSize2(p) && a[4]==MHeapCtrl(p) &&
        a[1]==base && a[3]==base && a[5]==base;
}

Bool HeapAlias(U8 *name,U8 *symbol,U8 *source,U8 *index,Bool published=FALSE)
{
  CHashGlblVar *g=HashFind(name,Fs->hash_table,HTT_GLBL_VAR);
  CHashExport *e=HashFind(symbol,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return g && e && g->data_addr==e->val && !g->import_name &&
        g->flags==GVF_ALIAS && !!(g->type&HTF_PUBLIC)==published &&
        g->src_link && StrMatch(source,g->src_link) && g->idx && !StrCmp(index,g->idx);
}

U0 HeapEntryProbe()
{
  I64 checks=0;
  U8 *p=MAlloc(39),*a=MAllocAligned(39,64,,3),*base=a+a(I64 *)[-1];
  if (HeapResults(NULL,NULL) && !MHeapCtrl(NULL) && !MSize(NULL) && !MSize2(NULL))
    checks|=1;
  if (HeapResults(p,p) && MHeapCtrl(p)==Fs->data_heap && MSize(p)>=39 &&
      MSize2(p)==MSize(p)+sizeof(CMemUsed))
    checks|=2;
  if (HeapResults(a,base) && a(I64 *)[-1]<0 && MSize(a)==MSize(base) &&
      MSize2(a)==MSize2(base) && MHeapCtrl(a)==Fs->data_heap)
    checks|=4;
  Free(a);
  Free(p);
  if (HeapAlias("sys_heap_dbg","SYS_HEAP_DBG_FLAG","KernelB.HH,180","Memory") &&
      HeapAlias("sys_var_init_val","SYS_VAR_INIT_VAL","KernelB.HH,187","Memory"))
    checks|=8;
  if (HeapAlias("sys_code_bp","SYS_CODE_BP","KernelB.HH,190","Memory/BlkPool",TRUE) &&
      HeapAlias("sys_data_bp","SYS_DATA_BP","KernelB.HH,191","Memory/BlkPool",TRUE))
    checks|=16;
  if (HeapAlias("mem_heap_base","MEM_HEAP_BASE","KernelB.HH,194","Memory/Info") &&
      HeapAlias("mem_physical_space","MEM_PHYSICAL_SPACE","KernelB.HH,197","Memory/Info"))
    checks|=32;
  "Heap entries %X DONE\n",checks;
}

HeapEntryProbe;
