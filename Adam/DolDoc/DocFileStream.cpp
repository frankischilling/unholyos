#include "DolDoc.hpp"

extern "C" bool StreamDocLock(CDoc *doc);
extern "C" void StreamDocUnlock(CDoc *doc);
extern "C" void StreamPrintCpp(const char *fmt, int64_t argc,
                              const uint64_t *argv, const uintptr_t *frame);

extern "C" void StreamDocCpp(CDoc *doc)
{
  const bool unlock_doc = StreamDocLock(doc);
  for (auto *entry = doc->head.next; entry != &doc->head; entry = entry->next) {
    switch (entry->Type()) {
    case DOCT_TEXT: {
      const uint64_t tag = reinterpret_cast<uintptr_t>(entry->tag);
      StreamPrintCpp("%s", 1, &tag, nullptr);
      break;
    }
    case DOCT_NEW_LINE:
      StreamPrintCpp("\n", 0, nullptr, nullptr);
      break;
    case DOCT_TAB:
      StreamPrintCpp("\t", 0, nullptr, nullptr);
      break;
    }
  }
  if (unlock_doc)
    StreamDocUnlock(doc);
}
