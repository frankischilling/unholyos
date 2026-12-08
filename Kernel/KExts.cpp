#include "KExts.hpp"

extern "C" {
const CCompilerImports *compiler_imports;
}

static uint64_t compiler_imports_lock;

bool CompilerImportsPublish(const CCompilerImports &imports)
{
  CMemLock lock(compiler_imports_lock);
  if (__atomic_load_n(&compiler_imports, __ATOMIC_ACQUIRE))
    return false;
  auto *storage = reinterpret_cast<CCompilerImports *>(
      MAlloc(sizeof(imports), adam_task->data_heap));
  if (!storage)
    return false;
  *storage = imports;
  __atomic_store_n(&compiler_imports, storage, __ATOMIC_RELEASE);
  return true;
}

CDocImports doc_imports;

bool DocImportsBind(CHashTable *table)
{
  constexpr const char *names[]{
      "DocUnlock","DocBottom","DocGetStr2","PopUpPickLst",
      "__unholyos_sysv.DocPrintPartialData"};
  constexpr size_t count=sizeof(names)/sizeof(*names);
  uintptr_t entries[count];
  for (size_t i=0;i<count;i++) {
    auto *entry=reinterpret_cast<const CHashExport *>(
        HashFind(names[i],table,HTT_EXPORT_SYS_SYM));
    if (!entry || !entry->val)
      return false;
    entries[i]=entry->val;
  }
  doc_imports={entries[0],entries[1],entries[2],entries[3],
               reinterpret_cast<decltype(doc_imports.DocPrintPartialData)>(entries[4])};
  return true;
}
