#include "DolDoc.hpp"

extern "C" void DocDumpBusy(int64_t us_delay);

extern "C" void DocDump(CDoc *doc,int64_t us_delay)
{
  if (!doc)
    return;
  const bool unlock=DocLock(*doc);
  auto *entry=doc->head.next;
  while (entry!=&doc->head) {
    CDocEntryBase *end;
    auto *text=DocScanLineCpp(doc,entry,nullptr,&end);
    if (!text)
      break;
    PutS(text);
    Free(text);
    entry=end;
    if (entry->Type()==DOCT_NEW_LINE) {
      PutS("\n");
      DocDumpBusy(us_delay);
      entry=entry->next;
    }
  }
  if (unlock)
    DocUnlock(*doc);
}

extern "C" CDocEntryBase *DocPutLineCpp(CDoc *doc,CDocEntryBase *entry)
{
  if (!doc)
    doc=DocPut();
  if (!doc || doc->doc_signature!=DOC_SIGNATURE_VAL || !entry)
    return nullptr;
  const bool unlock=DocLock(*doc);
  while (entry!=&doc->head && entry->Type()!=DOCT_NEW_LINE) {
    if ((entry->de_flags&DOCEF_TAG) && entry->tag) {
      for (const char *tag=entry->tag;*tag;tag++) {
        char bytes[]{*tag,static_cast<char>(*tag=='$'?'$':0),0};
        PutS(bytes);
      }
    } else if (entry->Type()==DOCT_TAB)
      PutS("\t");
    entry=entry->next;
  }
  PutS("\n");
  if (unlock)
    DocUnlock(*doc);
  return entry==&doc->head?entry:entry->next;
}
