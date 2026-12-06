#include "../KernelB.hpp"

static void BlkPoolMemInit(uintptr_t base,uint64_t bytes)
{
  if (!sys_mem_init_flag || !bytes || bytes>UINTPTR_MAX-base)
    return;
  uintptr_t end=base+bytes;
  if (!MEM_E820[0].type) {
    // E801 describes the contiguous legacy extended memory region.
    uintptr_t hi=SYS_16MEG_AREA_LIMIT+(uint64_t(MEM_E801[1])<<16);
    if (base>=SYS_16MEG_AREA_LIMIT && base<hi)
      MemSet(reinterpret_cast<void *>(base),sys_mem_init_val,
             (end<hi?end:hi)-base);
    return;
  }
  for (const auto &range:MEM_E820) {
    if (!range.type)
      break;
    if (range.type!=1 || range.len>UINTPTR_MAX-range.base)
      continue;
    uintptr_t lo=range.base>base?range.base:base;
    uintptr_t hi=range.base+range.len;
    if (hi>end)
      hi=end;
    if (lo<hi)
      MemSet(reinterpret_cast<void *>(lo),sys_mem_init_val,hi-lo);
  }
}

static bool BlkPoolAdd(CBlkPool *bp,uintptr_t base,uint64_t pags,bool boot)
{
  if (!pags || pags > UINT32_MAX)
    return false;
  const auto bytes=pags<<MEM_PAG_BITS;
  if (boot)
    BlkPoolMemInit(base,bytes);
  else if (sys_mem_init_flag)
    MemSet(reinterpret_cast<void *>(base),sys_mem_init_val,bytes);
  CMemLock lock(bp->locked_flags);
  auto *blk = reinterpret_cast<CMemBlk *>(base);
  blk->next = bp->mem_free_lst;
  blk->pags = pags;
  blk->mb_signature = MBS_UNUSED_SIGNATURE_VAL;
  bp->alloced_u8s+=bytes;
  bp->mem_free_lst = blk;
  return true;
}

extern "C" void BlkPoolAddCpp(CBlkPool *bp,CMemBlk *m,int64_t pags)
{
  BlkPoolAdd(bp,reinterpret_cast<uintptr_t>(m),pags,false);
}

static bool BlkPoolInit(CBlkPool *bp,uint64_t pags,bool boot)
{
  uintptr_t base = reinterpret_cast<uintptr_t>(bp);
  uintptr_t free_base =
      (base + sizeof(CBlkPool) + MEM_PAG_SIZE - 1) & -uintptr_t{MEM_PAG_SIZE};
  auto reserved=(free_base-base+MEM_PAG_SIZE-1)>>MEM_PAG_BITS;
  if (pags<=reserved || pags-reserved>UINT32_MAX)
    return false;

  MemSet(bp, 0, sizeof(CBlkPool));
  bp->alloced_u8s = reserved << MEM_PAG_BITS;
  return BlkPoolAdd(bp,free_base,pags-reserved,boot);
}

extern "C" void BlkPoolInitCpp(CBlkPool *bp,int64_t pags)
{
  BlkPoolInit(bp,pags,false);
}

bool BlkPoolsInit(CTask *task)
{
  uint64_t total = BIOSTotalMem();
  uint64_t code_limit = total;
  if (total > 0x100000000)
    code_limit = 0x80000000;
  else if (total > 0x80000000)
    code_limit = total / 4;

  if (code_limit <= SYS_16MEG_AREA_LIMIT ||
      !BlkPoolAdd(SYS_CODE_BP, SYS_16MEG_AREA_LIMIT,
                  (code_limit - SYS_16MEG_AREA_LIMIT) >> MEM_PAG_BITS,true))
    return false;
  MEM_HEAP_LIMIT = code_limit - 1;

  if (code_limit < total) {
    for (const auto &range : MEM_E820) {
      if (!range.type)
        break;
      if (range.type != 1)
        continue;

      uint64_t lo = range.base < code_limit ? code_limit : range.base;
      uint64_t hi = range.base + range.len;
      if (lo >= hi)
        continue;

      uint64_t pags = (hi - lo) >> MEM_PAG_BITS;
      if (!SYS_DATA_BP) {
        auto *pool = reinterpret_cast<CBlkPool *>(lo);
        if (!BlkPoolInit(pool,pags,true))
          return false;
        auto *hc = HeapCtrlInit(task, pool);
        if (!hc)
          return false;
        SYS_DATA_BP = pool;
        task->data_heap = hc;
      } else if (!BlkPoolAdd(SYS_DATA_BP,lo,pags,true)) {
        return false;
      }
    }
  }
  SYS_RUN_LEVEL |= RLF_FULL_HEAPS;
  return true;
}
