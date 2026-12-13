#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" uint64_t LineRep1Cpp(CDirEntry *tmpde)
{
  uint64_t res = 0;
  for (; tmpde; tmpde = tmpde->next) {
    uint64_t i = 0;
    if (tmpde->attr & RS_ATTR_DIR)
      i = LineRep1Cpp(tmpde->sub);
    else {
      auto *doc = DocReadCpp(tmpde->full_name, 0);
      if (doc && doc->head.next != &doc->head)
        i = int64_t(doc->head.last->y) + 2;
      DocDelCpp(doc);
    }
    tmpde->user_data = i;
    res += i;
  }
  return res;
}

extern "C" void LineRep2Cpp(CDoc *doc, const CDirEntry *tmpde)
{
  for (; tmpde; tmpde = tmpde->next) {
    uint64_t args[]{uint64_t(tmpde->user_data),
                    reinterpret_cast<uintptr_t>(tmpde->name),
                    reinterpret_cast<uintptr_t>(tmpde->full_name)};
    if (tmpde->attr & RS_ATTR_DIR) {
      DocPrintCpp(doc, "%8,d $TR+C,\"%s\"$\n$ID,2$", 2, args);
      LineRep2Cpp(doc, tmpde->sub);
      DocPrintCpp(doc, "$ID,-2$", 0, nullptr);
    } else
      DocPrintCpp(doc, "%8,d $LK,\"%s\",A=\"FI:%s\"$\n", 3, args);
  }
}

extern "C" uint64_t LineRepCpp(const char *files_find_mask,
                               const char *fu_flags)
{
  uint64_t flags = FileUtilityFlags("+r+S", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, flags);
  auto *doc = DocNewCpp(nullptr, nullptr);
  uint64_t res = 0;
  if (doc && tmpde1) {
    res = LineRep1Cpp(tmpde1);
    uint64_t args[]{res, reinterpret_cast<uintptr_t>(files_find_mask)};
    DocPrintCpp(doc, "%8,d $TR+C,\"%s\"$\n$ID,2$", 2, args);
    LineRep2Cpp(doc, tmpde1);
    DocPrintCpp(doc, "$ID,-2$", 0, nullptr);
  }
  DirTreeDelCpp(tmpde1);
  if (auto *dst = DocPut(); doc && dst)
    DocInsDoc(*dst, *doc);
  DocDelCpp(doc);
  return res;
}

extern "C" uint64_t SizeRep1Cpp(CDirEntry *tmpde, const uint64_t *_fuf_flags)
{
  uint64_t res = 0;
  for (; tmpde; tmpde = tmpde->next) {
    uint64_t i = tmpde->attr & RS_ATTR_DIR ? SizeRep1Cpp(tmpde->sub, _fuf_flags)
                                           : FileEntrySize(*tmpde, _fuf_flags);
    tmpde->user_data = i;
    res += i;
  }
  return res;
}

extern "C" void SizeRep2Cpp(CDoc *doc, const CDirEntry *tmpde)
{
  for (; tmpde; tmpde = tmpde->next) {
    uint64_t args[]{uint64_t(tmpde->user_data),
                    reinterpret_cast<uintptr_t>(tmpde->name),
                    reinterpret_cast<uintptr_t>(tmpde->full_name)};
    if (tmpde->attr & RS_ATTR_DIR) {
      DocPrintCpp(doc, "%10,d $TR+C,\"%s\"$\n$ID,2$", 2, args);
      SizeRep2Cpp(doc, tmpde->sub);
      DocPrintCpp(doc, "$ID,-2$", 0, nullptr);
    } else {
      DocPrintCpp(doc, "%10,d ", 1, args);
      DocPrintCpp(doc, "$LK,\"%s\",A=\"FI:%s\"$\n", 2, args + 1);
    }
  }
}

extern "C" uint64_t SizeRepCpp(const char *files_find_mask,
                               const char *fu_flags)
{
  uint64_t flags = FileUtilityFlags("+r", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, flags & FUG_FILES_FIND);
  auto *doc = DocNewCpp(nullptr, nullptr);
  uint64_t res = 0;
  if (doc && tmpde1) {
    flags &= FUF_EXPAND;
    res = SizeRep1Cpp(tmpde1, &flags);
    uint64_t args[]{res, reinterpret_cast<uintptr_t>(files_find_mask)};
    DocPrintCpp(doc, "%10,d $TR+C,\"%s\"$\n$ID,2$", 2, args);
    SizeRep2Cpp(doc, tmpde1);
    DocPrintCpp(doc, "$ID,-2$", 0, nullptr);
  }
  DirTreeDelCpp(tmpde1);
  if (auto *dst = DocPut(); doc && dst)
    DocInsDoc(*dst, *doc);
  DocDelCpp(doc);
  return res;
}
