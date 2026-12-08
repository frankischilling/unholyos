#include "../KernelB.hpp"

constexpr uintptr_t PAGE_4K_MASK=MEM_PAG_4K_SIZE-1;
static_assert((PAGE_4K_MASK >> MEM_PAG_BITS) < MEM_FREE_PAG_HASH_SIZE);

static uintptr_t MemPagEnd(const CMemBlk *blk)
{
  return reinterpret_cast<uintptr_t>(blk) +
         (uintptr_t{blk->pags} << MEM_PAG_BITS);
}

[[gnu::always_inline]]
static inline CMemBlk *MemPagPop(CMemBlk *&head,uintptr_t end_mask)
{
  auto **link = &head;
  while (auto *blk = *link) {
    if (!end_mask || !(MemPagEnd(blk) & end_mask)) {
      *link = blk->next;
      return blk;
    }
    link = &blk->next;
  }
  return nullptr;
}

static CMemBlk *MemPagTakeFallback(CBlkPool *bp,size_t pags,uintptr_t end_mask,
                                  unsigned i)
{
  auto **link = &bp->mem_free_lst;
  while (auto *blk = *link) {
    const auto end = MemPagEnd(blk);
    const auto tail = (end & end_mask) >> MEM_PAG_BITS;
    if (blk->pags >= pags + tail) {
      if (blk->pags == pags + tail)
        *link = blk->next;
      else
        blk->pags -= pags + tail;
      auto *res =
          reinterpret_cast<CMemBlk *>(end - ((pags + tail) << MEM_PAG_BITS));
      res->pags = pags;
      if (tail) {
        auto *rest = reinterpret_cast<CMemBlk *>(MemPagEnd(res));
        rest->pags = tail;
        rest->mb_signature = MBS_UNUSED_SIGNATURE_VAL;
        rest->next = bp->free_pag_hash[tail];
        bp->free_pag_hash[tail] = rest;
      }
      return res;
    }
    link = &blk->next;
  }

  // Try the normal placement before taking a larger block for a stack.
  if (!end_mask)
    while (++i < 64 - MEM_PAG_BITS)
      if (auto *blk = MemPagPop(bp->free_pag_hash2[i], 0))
        return blk;
  return nullptr;
}

[[gnu::always_inline]]
static inline CMemBlk *MemPagTake(CBlkPool *bp,size_t pags,uintptr_t end_mask)
{
  unsigned i=9;
  if (pags<MEM_FREE_PAG_HASH_SIZE) {
    if (auto *blk=MemPagPop(bp->free_pag_hash[pags],end_mask))
      return blk;
  } else {
    i=64-__builtin_clzll(pags-MEM_EXTRA_HASH2_PAGS);
    pags=(uint64_t{1}<<i)+MEM_EXTRA_HASH2_PAGS;
    if (auto *blk=MemPagPop(bp->free_pag_hash2[i],end_mask))
      return blk;
  }
  return MemPagTakeFallback(bp,pags,end_mask,i);
}

static CMemBlk *MemPagAlloc(size_t pags,CBlkPool *bp,CMemPagAlign align)
{
  if (!pags || pags > UINT32_MAX - MEM_EXTRA_HASH2_PAGS)
    return nullptr;
  if (!bp)
    bp=SYS_CODE_BP;
  CMemLock lock(bp->locked_flags);
  auto *blk=MemPagTake(bp,pags,align==CMemPagAlign::None ? 0 : PAGE_4K_MASK);
  if (!blk && align==CMemPagAlign::StackEnd)
    blk = MemPagTake(bp, pags, 0);
  if (blk)
    bp->used_u8s += uint64_t{blk->pags} << MEM_PAG_BITS;
  return blk;
}

extern "C" CMemBlk *MemPagAllocCpp(int64_t pags,CBlkPool *bp)
{
  return MemPagAlloc(pags,bp,CMemPagAlign::None);
}

extern "C" void MemPagFree(CMemBlk *blk,CBlkPool *bp)
{
  if (!blk)
    return;
  if (!bp)
    bp=SYS_CODE_BP;
  CMemLock lock(bp->locked_flags);
  const auto pags=blk->pags;
  blk->mb_signature=MBS_UNUSED_SIGNATURE_VAL;
  bp->used_u8s-=uint64_t{pags}<<MEM_PAG_BITS;
  auto &head=pags<MEM_FREE_PAG_HASH_SIZE?bp->free_pag_hash[pags]:
      bp->free_pag_hash2[63-__builtin_clzll(pags-MEM_EXTRA_HASH2_PAGS)];
  blk->next=head;
  head=blk;
}

CMemBlk *MemPagTaskAlloc(size_t pags,CHeapCtrl *hc,CMemPagAlign align)
{
  auto *blk=MemPagAlloc(pags,hc->bp,align);
  if (!blk)
    return nullptr;

  auto *head = reinterpret_cast<CMemBlk *>(&hc->next_mem_blk);
  blk->last = hc->last_mem_blk;
  blk->next = head;
  if (blk->last == head)
    hc->next_mem_blk = blk;
  else
    blk->last->next = blk;
  hc->last_mem_blk = blk;
  blk->mb_signature = MBS_USED_SIGNATURE_VAL;
  hc->alloced_u8s += uint64_t{blk->pags} << MEM_PAG_BITS;

  size_t count, threshold = MEM_HEAP_HASH_SIZE >> 4;
  do {
    count = 0;
    auto **link = &hc->malloc_free_lst;
    while (auto *unused = *link) {
      if (static_cast<size_t>(unused->size) < threshold) {
        *link = unused->next;
        auto &slot = hc->heap_hash[unused->size / sizeof(void *)];
        unused->next = slot;
        slot = unused;
      } else {
        count++;
        link = &unused->next;
      }
    }
    threshold <<= 1;
  } while (count > 8 && threshold <= MEM_HEAP_HASH_SIZE);
  return blk;
}

void MemPagTaskUnlink(CMemBlk *blk, CHeapCtrl *hc)
{
  auto *head = reinterpret_cast<CMemBlk *>(&hc->next_mem_blk);
  if (blk->last == head)
    hc->next_mem_blk = blk->next;
  else
    blk->last->next = blk->next;
  if (blk->next == head)
    hc->last_mem_blk = blk->last;
  else
    blk->next->last = blk->last;
}

void MemPagTaskFree(CMemBlk *blk, CHeapCtrl *hc)
{
  if (blk->mb_signature != MBS_USED_SIGNATURE_VAL)
    SysBadFree(blk);

  MemPagTaskUnlink(blk, hc);
  hc->alloced_u8s-=uint64_t{blk->pags}<<MEM_PAG_BITS;
  MemPagFree(blk,hc->bp);
}

[[noreturn]] void SysBadFree(const void *ptr)
{
  SerialPutS("Bad Free: ");
  SerialPutHex(reinterpret_cast<uintptr_t>(ptr));
  SerialPutS("\r\n");
  for (;;)
    asm volatile("cli; hlt");
}
