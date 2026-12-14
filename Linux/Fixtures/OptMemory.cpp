#include "../../Kernel/KernelB.UHPP"

#include <cstdlib>

// The optimizer probes run the kernel's native sort with host storage.
CHeapCtrl *MemTaskHeap(void *)
{
  return nullptr;
}

uint8_t *MAlloc(size_t size,CHeapCtrl *)
{
  return static_cast<uint8_t *>(std::malloc(size));
}

void Free(void *ptr)
{
  std::free(ptr);
}

uint8_t *CAlloc(size_t size,CHeapCtrl *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" int64_t CallHolyC2(uintptr_t,uint64_t,uint64_t)
{
  std::abort();
}
