#include "../KernelB.hpp"

extern "C" void HeapLogCall(uintptr_t entry,uintptr_t addr,const uintptr_t *frame);

[[gnu::always_inline]] static inline bool HeapLogActive()
{
  return sys_semas &&
      (__atomic_load_n(&sys_semas[SEMA_HEAPLOG_ACTIVE].flags,__ATOMIC_RELAXED)&1);
}

static void HeapLogNotify(unsigned slot,void *addr,const uintptr_t *frame)
{
  const auto entry=ext?__atomic_load_n(&ext[slot],__ATOMIC_RELAXED):nullptr;
  if (entry) {
    const auto fn=reinterpret_cast<uintptr_t>(entry);
    const auto arg=reinterpret_cast<uintptr_t>(addr);
    if (frame)
      HeapLogCall(fn,arg,frame);
    else
      CallHolyC1(fn,arg);
  }
}

CHeapCtrl *MemTaskHeap(void *mem_task)
{
  if (!mem_task)
    mem_task = CurrentTask();
  static_assert(offsetof(CTask, task_signature) ==
                offsetof(CHeapCtrl, hc_signature));
  uint32_t signature;
  MemCpy(&signature,
         static_cast<uint8_t *>(mem_task) + offsetof(CTask, task_signature),
         sizeof(signature));
  if (signature == TASK_SIGNATURE_VAL)
    return static_cast<CTask *>(mem_task)->data_heap;
  return static_cast<CHeapCtrl *>(mem_task);
}

static CMemUnused *MAllocSmallChunk(size_t size, CHeapCtrl *hc)
{
  auto *blk =
      MemPagTaskAlloc((size + 16 * MEM_PAG_SIZE - 1) >> MEM_PAG_BITS, hc);
  if (!blk)
    return nullptr;

  size_t bytes = uint64_t{blk->pags} << MEM_PAG_BITS;
  auto *merge = hc->last_mergable;
  if (reinterpret_cast<uintptr_t>(blk) + bytes ==
      reinterpret_cast<uintptr_t>(merge)) {
    blk->pags += merge->pags;
    MemPagTaskUnlink(merge, hc);
  }
  hc->last_mergable = blk;

  auto *unused = reinterpret_cast<CMemUnused *>(blk + 1);
  unused->size = bytes - sizeof(CMemBlk);
  unused->next = hc->malloc_free_lst;
  hc->malloc_free_lst = unused;
  return unused;
}

static CMemUsed *MAllocSmall(size_t size, CHeapCtrl *hc)
{
  auto &slot = hc->heap_hash[size / sizeof(void *)];
  if (auto *unused = slot) {
    slot = unused->next;
    return reinterpret_cast<CMemUsed *>(unused);
  }

  auto **link = &hc->malloc_free_lst;
  while (auto *unused = *link) {
    size_t available = unused->size;
    if (available == size) {
      *link = unused->next;
      return reinterpret_cast<CMemUsed *>(unused);
    }
    if (available >= size + sizeof(CMemUnused)) {
      unused->size -= size;
      return reinterpret_cast<CMemUsed *>(reinterpret_cast<uintptr_t>(unused) +
                                          unused->size);
    }
    link = &unused->next;
  }

  auto *unused = MAllocSmallChunk(size, hc);
  if (!unused)
    return nullptr;
  unused->size -= size;
  return reinterpret_cast<CMemUsed *>(reinterpret_cast<uintptr_t>(unused) +
                                      unused->size);
}

static uint8_t *MAllocSize(size_t size,CHeapCtrl *hc,bool align_end,
                           const uintptr_t *frame=nullptr,bool dedicated_page=false)
{
  if (!hc || hc->hc_signature != HEAP_CTRL_SIGNATURE_VAL ||
      size > SIZE_MAX - sizeof(CMemUsed) - sizeof(CMemBlk) - MEM_PAG_SIZE - 7)
    return nullptr;
  size = (size + sizeof(CMemUsed) + 7) & ~size_t{7};

  CMemUsed *used;
  {
    CMemLock lock(hc->locked_flags);
    if (dedicated_page || size >= MEM_HEAP_HASH_SIZE) {
      const auto pags=dedicated_page ? MEM_PAG_4K_SIZE>>MEM_PAG_BITS :
          (size+sizeof(CMemBlk)+MEM_PAG_SIZE-1)>>MEM_PAG_BITS;
      const auto align=dedicated_page ? CMemPagAlign::PageEnd :
          align_end ? CMemPagAlign::StackEnd : CMemPagAlign::None;
      auto *blk=MemPagTaskAlloc(pags,hc,align);
      if (!blk)
        return nullptr;
      used = reinterpret_cast<CMemUsed *>(blk + 1);
      if (!dedicated_page)
        size = (uint64_t{blk->pags} << MEM_PAG_BITS) - sizeof(CMemBlk);
    } else if (!(used = MAllocSmall(size, hc))) {
      return nullptr;
    }
    hc->used_u8s += size;
    used->size = size;
    used->hc = hc;
  }

  auto *res=reinterpret_cast<uint8_t *>(used + 1);
  if (__builtin_expect(HeapLogActive(),false))
    HeapLogNotify(EXT_HEAPLOG_MALLOC,res,frame);
  if (sys_heap_init_flag&1)
    MemSet(res,sys_heap_init_val,size-sizeof(CMemUsed));
  return res;
}

uint8_t *MAlloc(size_t size, CHeapCtrl *hc)
{
  return MAllocSize(size, hc, false);
}

// Reserve a full 4 KiB page and report the ordinary small-block size.
uint8_t *MAllocDedicatedPage(size_t size,CHeapCtrl *hc)
{
  if (size > MEM_HEAP_HASH_SIZE-sizeof(CMemUsed)-8)
    return nullptr;
  return MAllocSize(size,hc,false,nullptr,true);
}

uint8_t *MAllocStack(size_t size, CHeapCtrl *hc)
{
  return MAllocSize(size, hc, true);
}

static uint8_t *CAllocWithFrame(size_t size,CHeapCtrl *hc,const uintptr_t *frame)
{
  auto *ptr=MAllocSize(size,hc,false,frame);
  if (ptr)
    MemSet(ptr, 0, size);
  return ptr;
}

uint8_t *CAlloc(size_t size,CHeapCtrl *hc)
{
  return CAllocWithFrame(size,hc,nullptr);
}

static uint8_t *MAllocAlignedWithFrame(size_t size,size_t alignment,CHeapCtrl *hc,
                                      int64_t misalignment,const uintptr_t *frame)
{
  if (!alignment || (alignment & (alignment - 1)))
    return nullptr;
  size_t mask = alignment - 1;
  const auto reserve = static_cast<__int128>(mask) + sizeof(int64_t) + misalignment;
  if (reserve < sizeof(int64_t) || reserve > INT64_MAX || size > SIZE_MAX - reserve)
    return nullptr;
  const size_t extra = reserve;
  auto *ptr=MAllocSize(size+extra,hc,false,frame);
  if (!ptr)
    return nullptr;
  uintptr_t base = reinterpret_cast<uintptr_t>(ptr);
  uintptr_t addr = ((base + sizeof(int64_t) + mask) & ~mask) + misalignment;
  if (addr - base < sizeof(int64_t) || addr - base > extra) {
    Free(ptr);
    return nullptr;
  }
  int64_t offset = -static_cast<int64_t>(addr - base);
  MemCpy(reinterpret_cast<void *>(addr - sizeof(offset)), &offset,
         sizeof(offset));
  return reinterpret_cast<uint8_t *>(addr);
}

uint8_t *MAllocAligned(size_t size,size_t alignment,CHeapCtrl *hc,int64_t misalignment)
{
  return MAllocAlignedWithFrame(size,alignment,hc,misalignment,nullptr);
}

static CMemUsed *MemUsed(const void *ptr)
{
  if (!ptr)
    return nullptr;

  auto addr = reinterpret_cast<uintptr_t>(ptr);
  int64_t size_field;
  MemCpy(&size_field, reinterpret_cast<void *>(addr - sizeof(size_field)),
         sizeof(size_field));
  if (size_field < 0)
    addr += size_field;
  return reinterpret_cast<CMemUsed *>(addr - sizeof(CMemUsed));
}

size_t MSize(const void *ptr)
{
  return ptr ? MSize2(ptr) - sizeof(CMemUsed) : 0;
}

size_t MSize2(const void *ptr)
{
  auto *used = MemUsed(ptr);
  return used ? used->size : 0;
}

static void FreeWithFrame(void *ptr,const uintptr_t *frame,bool dedicated_page=false)
{
  if (__builtin_expect(HeapLogActive(),false)) {
    auto *used=MemUsed(ptr);
    HeapLogNotify(EXT_HEAPLOG_FREE,used?used+1:nullptr,frame);
  }
  auto *used = MemUsed(ptr);
  if (!used)
    return;
  auto *hc = used->hc;
  if (!hc || hc->hc_signature != HEAP_CTRL_SIGNATURE_VAL)
    SysBadFree(ptr);

  CMemLock lock(hc->locked_flags);
  size_t size = used->size;
  hc->used_u8s -= size;
  if (!dedicated_page && size < MEM_HEAP_HASH_SIZE) {
    auto *unused = reinterpret_cast<CMemUnused *>(used);
    auto &slot = hc->heap_hash[size / sizeof(void *)];
    unused->next = slot;
    slot = unused;
  } else {
    auto *blk = reinterpret_cast<CMemBlk *>(reinterpret_cast<uintptr_t>(used) -
                                            sizeof(CMemBlk));
    MemPagTaskFree(blk, hc);
  }
}

void Free(void *ptr)
{
  FreeWithFrame(ptr,nullptr);
}

void FreeDedicatedPage(void *ptr)
{
  FreeWithFrame(ptr,nullptr,true);
}

extern "C" uint8_t *MAllocCpp(size_t size, void *mem_task)
{
  return MAlloc(size, MemTaskHeap(mem_task));
}

extern "C" uint8_t *CAllocCpp(size_t size, void *mem_task)
{
  return CAlloc(size, MemTaskHeap(mem_task));
}

extern "C" uint8_t *ACAllocCpp(size_t size)
{
  return CAllocCpp(size, adam_task);
}

static uint8_t *AllocOrThrow(uint8_t *ptr)
{
  if (!ptr)
    RaiseHolyC(0x6D654D74754FULL); // 'OutMem'
  return ptr;
}

extern "C" uint8_t *MAllocOrThrowCpp(size_t size,void *mem_task,const uintptr_t *frame)
{
  return AllocOrThrow(MAllocSize(size,MemTaskHeap(mem_task),false,frame));
}

extern "C" uint8_t *AMAllocOrThrowCpp(size_t size,const uintptr_t *frame)
{
  return MAllocOrThrowCpp(size,adam_task,frame);
}

extern "C" uint8_t *CAllocOrThrowCpp(size_t size,void *mem_task,const uintptr_t *frame)
{
  return AllocOrThrow(CAllocWithFrame(size,MemTaskHeap(mem_task),frame));
}

extern "C" uint8_t *ACAllocOrThrowFromHolyC(size_t size,const uintptr_t *frame)
{
  return CAllocOrThrowCpp(size,adam_task,frame);
}

extern "C" uint8_t *ACAllocOrThrowCpp(size_t size)
{
  return ACAllocOrThrowFromHolyC(size,nullptr);
}

extern "C" void FreeCpp(void *ptr,const uintptr_t *frame)
{
  FreeWithFrame(ptr,frame);
}

extern "C" size_t MSizeCpp(const void *ptr)
{
  return MSize(ptr);
}

extern "C" size_t MSize2Cpp(const void *ptr)
{
  return MSize2(ptr);
}

extern "C" CHeapCtrl *MHeapCtrlCpp(const void *ptr)
{
  auto *used = MemUsed(ptr);
  return used ? used->hc : nullptr;
}

extern "C" uint8_t *MAllocIdentFromHolyC(const void *src,void *mem_task,
                                        const uintptr_t *frame)
{
  if (!src)
    return nullptr;
  size_t size = MSize(src);
  auto *ptr=MAllocSize(size,MemTaskHeap(mem_task),false,frame);
  if (ptr)
    MemCpy(ptr, src, size);
  return ptr;
}

extern "C" uint8_t *MAllocIdentCpp(const void *src,void *mem_task)
{
  return MAllocIdentFromHolyC(src,mem_task,nullptr);
}

extern "C" uint8_t *AMAllocIdentCpp(const void *src,const uintptr_t *frame)
{
  return MAllocIdentFromHolyC(src,adam_task,frame);
}

extern "C" uint8_t *MAllocAlignedCpp(size_t size,size_t alignment,void *mem_task,
                                      int64_t misalignment,const uintptr_t *frame)
{
  return MAllocAlignedWithFrame(size,alignment,MemTaskHeap(mem_task),misalignment,frame);
}

extern "C" uint8_t *CAllocAlignedCpp(size_t size,size_t alignment,void *mem_task,
                                      int64_t misalignment,const uintptr_t *frame)
{
  auto *ptr=MAllocAlignedCpp(size,alignment,mem_task,misalignment,frame);
  if (ptr)
    MemSet(ptr, 0, size);
  return ptr;
}

static char *StrNewWithFrame(const char *src,CHeapCtrl *hc,const uintptr_t *frame)
{
  if (!src)
    src = "";
  size_t size = StrLen(src) + 1;
  auto *ptr=MAllocSize(size,hc,false,frame);
  if (ptr)
    MemCpy(ptr, src, size);
  return reinterpret_cast<char *>(ptr);
}

char *StrNew(const char *src,CHeapCtrl *hc)
{
  return StrNewWithFrame(src,hc,nullptr);
}

extern "C" char *StrNewCpp(const char *src,void *mem_task,const uintptr_t *frame)
{
  return StrNewWithFrame(src,MemTaskHeap(mem_task),frame);
}

extern "C" char *AStrNewCpp(const char *src,const uintptr_t *frame)
{
  return StrNewWithFrame(src,adam_task->data_heap,frame);
}
