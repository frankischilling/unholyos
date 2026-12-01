#include "DolDoc.hpp"

extern "C" [[noreturn]] void DocGetExit();

extern "C" char *DocGetStr2Cpp(int64_t flags)
{
  auto *doc = DocPut();
  if (IsRawCpp() || !doc)
    return SysGetStr2Cpp(flags);
  DocPutS(*doc, "$PT$", 4);
  int64_t ch, sc;
  do {
    ch = DocGetKeyCpp(&sc);
    if (ch == CH_ESC) {
      if (auto *d = DocPut()) {
        DocLock(*d);
        if (d->cur_entry != &d->head) {
          if (auto *entry = DocEntryCopy(*d, *d->cur_entry)) {
            DocBottomCpp(d);
            DocEntryRunCpp(d, entry, true, nullptr);
            DocEntryDel(*d, *entry);
          }
        }
        DocUnlock(*d);
      }
      if (flags & GSF_WITH_NEW_LINE)
        break;
    }
    if (ch == CH_SHIFT_ESC) {
      if (flags & GSF_SHIFT_ESC_EXIT)
        DocGetExit();
      DocPutS(*doc, "$PT$$FG$$BG$", 12);
      return StrNew("", CurrentTask()->data_heap);
    }
  } while (ch != '\n' || (flags & GSF_WITH_NEW_LINE) ||
           (sc & (SCF_CTRL | SCF_SHIFT)) == (SCF_CTRL | SCF_SHIFT));

  const auto unlock = DocLock(*doc);
  auto *entry = doc->cur_entry->last;
  while (entry != &doc->head && entry->Type() != DOCT_PMT &&
         ((flags & GSF_WITH_NEW_LINE) || entry->Type() != DOCT_NEW_LINE))
    entry = entry->last;
  if (!(flags & GSF_WITH_NEW_LINE) && entry->Type() == DOCT_NEW_LINE) {
    entry = entry->last;
    while (entry != &doc->head && entry->Type() != DOCT_PMT &&
           entry->Type() != DOCT_NEW_LINE)
      entry = entry->last;
  }
  CDocEntryBase *end;
  auto *res = DocScanLineCpp(doc, entry->next, nullptr, &end);
  while (res && (flags & GSF_WITH_NEW_LINE) && end != &doc->head &&
         end->Type() == DOCT_NEW_LINE) {
    auto *next = DocScanLineCpp(doc, end->next, nullptr, &end);
    uint64_t args[]{reinterpret_cast<uintptr_t>(res),
                    reinterpret_cast<uintptr_t>(next)};
    auto *joined = next ? MStrPrintCpp("%s\n%s", 2, args) : nullptr;
    Free(next);
    Free(res);
    res = joined;
  }
  DocPutS(*doc, "$PT$$FG$$BG$", 12);
  if (unlock)
    DocUnlock(*doc);
  return res;
}
