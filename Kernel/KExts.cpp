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
  auto *unlock = reinterpret_cast<const CHashExport *>(
      HashFind("DocUnlock", table, HTT_EXPORT_SYS_SYM));
  auto *bottom = reinterpret_cast<const CHashExport *>(
      HashFind("DocBottom", table, HTT_EXPORT_SYS_SYM));
  auto *get_str = reinterpret_cast<const CHashExport *>(
      HashFind("DocGetStr2", table, HTT_EXPORT_SYS_SYM));
  auto *pick_list = reinterpret_cast<const CHashExport *>(
      HashFind("PopUpPickLst", table, HTT_EXPORT_SYS_SYM));
  if (!unlock || !unlock->val || !bottom || !bottom->val ||
      !get_str || !get_str->val || !pick_list || !pick_list->val)
    return false;
  doc_imports = {unlock->val, bottom->val, get_str->val, pick_list->val};
  return true;
}
