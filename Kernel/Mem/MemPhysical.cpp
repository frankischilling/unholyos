#include "../KernelB.hpp"

constexpr uint32_t MRT_UNUSED = 0;
constexpr uint32_t MRT_DEV = 2;

[[gnu::noinline]] static void MemDevLock()
{
  uint8_t old;
  do {
    asm volatile("lock btsq $0,%1; setc %0"
                 : "=q"(old),"+m"(sys_semas[SEMA_DEV_MEM].flags) : : "cc","memory");
    if (!old)
      return;
    _YIELD();
  } while (true);
}

[[gnu::noinline]] static void MemDevUnlock()
{
  asm volatile("lock btrq $0,%0"
               : "+m"(sys_semas[SEMA_DEV_MEM].flags) : : "cc","memory");
}

static void Mem32LinkBefore(CMemRange *range, CMemRange *next)
{
  range->next = next;
  range->last = next->last;
  next->last->next = range;
  next->last = range;
}

enum class CMem32Insert
{
  Rejected,
  Inserted,
  OutOfMemory
};

static CMem32Insert Mem32DevIns(CMemRange *range, CHeapCtrl *hc)
{
  auto *head = &dev.mem32_head;
  for (auto *free = head->next; free != head; free = free->next) {
    if (free->type != MRT_UNUSED || range->base < free->base)
      continue;
    uintptr_t offset = range->base - free->base;
    if (offset > free->size || range->size > free->size - offset)
      continue;

    if (offset) {
      auto *prefix =
          reinterpret_cast<CMemRange *>(MAlloc(sizeof(CMemRange), hc));
      if (!prefix)
        return CMem32Insert::OutOfMemory;
      prefix->type = MRT_UNUSED;
      prefix->flags = 0;
      prefix->base = free->base;
      prefix->size = offset;
      Mem32LinkBefore(prefix, free);
    }

    Mem32LinkBefore(range, free);
    free->base = range->base + range->size;
    free->size -= offset + range->size;
    if (!free->size) {
      free->last->next = free->next;
      free->next->last = free->last;
      Free(free);
    }
    return CMem32Insert::Inserted;
  }
  return CMem32Insert::Rejected;
}

bool Mem32DevInit(CHeapCtrl *hc)
{
  auto *head = &dev.mem32_head;
  QueInit(head->next, head->last);
  auto *range = reinterpret_cast<CMemRange *>(MAlloc(sizeof(CMemRange), hc));
  if (!range)
    return false;
  range->type = MRT_UNUSED;
  range->flags = 0;
  range->base = 0xE0000000;
  range->size = 0x10000000;
  Mem32LinkBefore(range, head);

  for (const auto &entry : MEM_E820) {
    if (!entry.type)
      break;
    range = reinterpret_cast<CMemRange *>(MAlloc(sizeof(CMemRange), hc));
    if (!range)
      return false;
    range->type = entry.type;
    range->flags = 0;
    range->base = entry.base;
    range->size = entry.len;
    auto result = Mem32DevIns(range, hc);
    if (result != CMem32Insert::Inserted)
      Free(range);
    if (result == CMem32Insert::OutOfMemory)
      return false;
  }
  return true;
}

extern "C" uintptr_t Mem32DevAlloc(int64_t size,int64_t alignment)
{
  MemDevLock();
  auto *head=&dev.mem32_head;
  auto *hc=adam_task->data_heap;
  const auto align_mask=uint64_t(alignment)-1;
  uintptr_t result=0;
  for (auto *free=head->next;free!=head;free=free->next) {
    auto base=(free->base+align_mask)&~align_mask;
    if (free->type!=MRT_UNUSED || base+uint64_t(size)-1>=free->base+free->size)
      continue;
    auto *range=reinterpret_cast<CMemRange *>(MAlloc(sizeof(CMemRange),hc));
    if (range) {
      range->type=MRT_DEV;
      range->flags=0;
      range->base=base;
      range->size=uint64_t(size);
      if (Mem32DevIns(range,hc)==CMem32Insert::Inserted)
        result=range->base;
      else
        Free(range);
    }
    break;
  }
  MemDevUnlock();
  return result;
}

extern "C" void Mem32DevFree(uintptr_t base)
{
  if (!base)
    return;
  MemDevLock();
  auto *head=&dev.mem32_head;
  for (auto *range=head->next;range!=head;range=range->next)
    if (range->base==base) {
      range->type=MRT_UNUSED;
      break;
    }
  MemDevUnlock();
}

static void InvlPg(uintptr_t addr)
{
  asm volatile("invlpg (%0)" : : "r"(addr) : "memory");
}

extern "C" uintptr_t Mem64DevAlloc(const int64_t *pages1Gig)
{
  constexpr uintptr_t gig = uintptr_t{1} << 30;
  auto i=uint64_t(*pages1Gig);
  MemDevLock();
  while (i--) {
    uintptr_t base = (dev.mem64_ptr -= gig);
    for (uintptr_t offset=0;offset<gig;offset+=mem_page_size) {
      auto *pte = MemPageTable(base + offset);
      *pte = (*pte & ~uint64_t{0x18}) | 0x11;
      InvlPg(base);
    }
  }
  MemDevUnlock();
  return dev.mem64_ptr;
}

extern "C" void Mem64DevFree(uintptr_t base,int64_t pages1Gig)
{
  if (!base)
    return;
  MemDevLock();
  if (base==dev.mem64_ptr)
    dev.mem64_ptr+=uint64_t(pages1Gig)<<30;
  MemDevUnlock();
}

void UncachedAliasAlloc()
{
  constexpr uintptr_t bytes = uintptr_t{1} << 32;
  const int64_t pages1Gig=4;
  dev.uncached_alias=Mem64DevAlloc(&pages1Gig);
  for (uintptr_t offset=0;offset<bytes;offset+=mem_page_size) {
    uintptr_t addr = dev.uncached_alias + offset;
    *MemPageTable(addr) = offset | 0x197;
    InvlPg(addr);
  }
}

uint64_t BIOSTotalMem()
{
  uint64_t e801 =
      0x100000 + (uint64_t{MEM_E801[0]} << 10) + (uint64_t{MEM_E801[1]} << 16);
  uint64_t e820 = 0;
  for (const auto &range : MEM_E820) {
    if (!range.type)
      break;
    if (range.type == 1)
      e820 += range.len;
  }
  return e801 > e820 ? e801 : e820;
}

extern "C" int64_t Scale2Mem(int64_t min,int64_t max,int64_t limit)
{
  const auto *bp=SYS_DATA_BP?SYS_DATA_BP:SYS_CODE_BP;
  auto i=bp->alloced_u8s;
  if (i>=limit)
    return max;
  // HolyC wraps the subtraction and multiplication before signed division.
  auto product=int64_t((uint64_t(max)-uint64_t(min))*uint64_t(i));
  return int64_t(uint64_t(min)+uint64_t(product/limit));
}
