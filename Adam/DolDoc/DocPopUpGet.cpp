#include "DolDoc.hpp"

extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

extern "C" char *PopUpGetStr2Cpp(const char *header, CTask *mem_task)
{
  if (header) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(header);
    PrintCpp("%s", 1, &arg);
  }
  auto *st = GetStrCpp(nullptr, nullptr, GSF_WITH_NEW_LINE);
  auto *res = st ? StrNew(st, MemTaskHeap(mem_task)) : nullptr;
  Free(st);
  return res;
}

extern "C" char *PopUpGetStrCpp(const char *header)
{
  auto *task = CurrentTask();
  const uint64_t args[]{reinterpret_cast<uintptr_t>(header),
                        reinterpret_cast<uintptr_t>(task)};
  auto *st = MStrPrintCpp("PopUpGetStr2(0x%X,0x%X);", 2, args);
  auto *res = reinterpret_cast<char *>(PopUpCpp(st, task, nullptr));
  Free(st);
  return res;
}
