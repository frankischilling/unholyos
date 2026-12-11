#include "DolDoc.hpp"

bool DocHelpRegister(const char *index,const char *file,const char *source,
                     uint64_t line)
{
  auto *task = CurrentTask();
  auto *entry = reinterpret_cast<CHashSrcSym *>(
      CAlloc(sizeof(CHashSrcSym), task->data_heap));
  if (!entry)
    return false;
  entry->hash.type = HTT_HELP_FILE | HTF_PUBLIC;
  entry->hash.str = FileNameAbs(file, *task);
  const uint64_t args[]{reinterpret_cast<uintptr_t>(source),line};
  entry->src_link = MStrPrintCpp("FL:::%s,%d",2,args);
  entry->idx = StrNew(index, task->data_heap);
  if (!entry->hash.str || !entry->src_link || !entry->idx) {
    HashDel(&entry->hash);
    return false;
  }
  HashAdd(&entry->hash, task->hash_table);
  return true;
}

bool DolDocHelpInit()
{
  return DocHelpRegister("DolDoc","::/Doc/DolDoc.DD.Z",
                         "/Adam/DolDoc/MakeDocHelp.cpp",__LINE__);
}
