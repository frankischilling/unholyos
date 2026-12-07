#include "DolDoc.hpp"

bool DolDocHelpInit()
{
  // MakeDoc.HC registers this document as the heading for HI:DolDoc.
  const uint64_t line = __LINE__;
  auto *task = CurrentTask();
  auto *entry = reinterpret_cast<CHashSrcSym *>(
      CAlloc(sizeof(CHashSrcSym), task->data_heap));
  if (!entry)
    return false;
  entry->hash.type = HTT_HELP_FILE | HTF_PUBLIC;
  entry->hash.str = FileNameAbs("::/Doc/DolDoc.DD.Z", *task);
  entry->src_link = MStrPrintCpp("FL:::/Adam/DolDoc/MakeDocHelp.cpp,%d", 1, &line);
  entry->idx = StrNew("DolDoc", task->data_heap);
  if (!entry->hash.str || !entry->src_link || !entry->idx) {
    HashDel(&entry->hash);
    return false;
  }
  HashAdd(&entry->hash, task->hash_table);
  return true;
}
