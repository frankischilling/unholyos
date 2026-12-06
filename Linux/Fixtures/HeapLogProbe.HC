#include "::/Adam/Opt/Utils/HeapLog.HC"

asm {
  IMPORT _MALLOC,MAllocAligned;
_HEAP_LOG_PROBE_ALLOC::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  PUSH 63
  CALL _MALLOC
_HEAP_LOG_PROBE_RETURN::
  POP RBP
  RET1 8
_HEAP_LOG_PROBE_ALIGNED::
  PUSH RBP
  MOV RBP,RSP
  PUSH 0
  PUSH U64 [RBP+16]
  PUSH 64
  PUSH 67
  CALL MAllocAligned
_HEAP_LOG_PROBE_ALIGNED_RETURN::
  POP RBP
  RET1 8
}
_extern _HEAP_LOG_PROBE_ALLOC U8 *HeapLogProbeAlloc(CHeapCtrl *hc);
_extern _HEAP_LOG_PROBE_RETURN U0 HeapLogProbeReturn();
_extern _HEAP_LOG_PROBE_ALIGNED U8 *HeapLogProbeAligned(CHeapCtrl *hc);
_extern _HEAP_LOG_PROBE_ALIGNED_RETURN U0 HeapLogProbeAlignedReturn();

CHeapLog *HeapLogProbeFind(U8 *addr)
{
  CHeapLogHash *head=&heaplog_head[addr>>3&(HL_HASH_SIZE-1)];
  CHeapLog *node=head->next;
  while (node!=head) {
    if (node->addr==addr)
      return node;
    node=node->next;
  }
  return NULL;
}

Bool HeapLogProbeReport(Bool report_sizes,I64 size)
{
  Bool pass,raw=Raw(OFF);
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  U8 *result,*total=MStrPrint("Total:%08X",size);
  Fs->put_doc=doc;
  if (report_sizes)
    HeapLogSizeRep(OFF);
  else
    HeapLogAddrRep(ON);
  Fs->put_doc=saved;
  Raw(raw);
  result=DocSave(doc);
  pass=StrMatch(total,result)!=NULL;
  Free(total);
  Free(result);
  DocDel(doc);
  return pass;
}

U0 HeapLogProbe()
{
  I64 checks=0;
  CHeapCtrl *watched=HeapCtrlInit(,,sys_data_bp),*other=HeapCtrlInit(,,sys_data_bp);
  CHeapLog *node;
  U8 *direct,*aligned,*base,*unwatched;
  if (!HeapLog(ON,watched) && heaplog_hc && heaplog_head &&
      Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0))
    checks|=1;
  direct=HeapLogProbeAlloc(watched);
  node=HeapLogProbeFind(direct);
  if (node && node->caller[0]==&HeapLogProbeReturn && MHeapCtrl(direct)==watched)
    checks|=2;
  aligned=HeapLogProbeAligned(watched);
  base=aligned+aligned(I64 *)[-1];
  node=HeapLogProbeFind(base);
  if (base!=aligned && !(aligned&63) && node &&
      node->caller[1]==&HeapLogProbeAlignedReturn &&
      !HeapLogProbeFind(aligned))
    checks|=4;
  unwatched=MAlloc(17,other);
  if (!HeapLogProbeFind(unwatched))
    checks|=8;
  Free(unwatched);
  Free(NULL);
  if (HeapLogProbeReport(FALSE,MSize(base)+MSize(direct)) &&
      Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0))
    checks|=16;
  Free(aligned);
  if (!HeapLogProbeFind(base) && HeapLogProbeFind(direct))
    checks|=32;
  if (HeapLogProbeReport(TRUE,MSize(direct)) &&
      !Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) &&
      !heaplog_hc && !heaplog_head &&
      !ext[EXT_HEAPLOG_MALLOC] && !ext[EXT_HEAPLOG_FREE])
    checks|=64;
  Free(direct);
  HeapCtrlDel(watched);
  HeapCtrlDel(other);
  "Heap log %X DONE\n",checks;
}
HeapLogProbe;
