#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

extern "C" void ToDolDocCpp(const char *files_find_mask, const char *fu_flags)
{
  const auto fuf_flags = FileUtilityFlags("+r+f+F", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(tmpde->full_name);
    PrintCpp("%s\n", 1, &arg);
    auto *doc = DocReadCpp(tmpde->full_name, DOCF_PLAIN_TEXT | DOCF_DBL_DOLLARS);
    DocWriteCpp(doc, false);
    DocDelCpp(doc);
  }
  DirTreeDelCpp(tmpde1);
}
