#include "../KernelB.hpp"

extern "C" uint64_t *MemPageTable(uintptr_t addr)
{
  if (mem_page_size&(1ULL<<30))
    return reinterpret_cast<uint64_t *>(MEM_PML3)+(addr>>30);
  return reinterpret_cast<uint64_t *>(MEM_PML2)+(addr>>21);
}
