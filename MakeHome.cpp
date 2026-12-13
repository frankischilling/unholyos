#include "HomeSys.hpp"
#include "Adam/AHash.hpp"
#include "Adam/MakeAdam.hpp"
#include "Compiler/CompilerA.hpp"
#include "Kernel/KernelB.hpp"

static bool HomeInclude(const char *name,bool *found=nullptr)
{
  CDirEntry file;
  const bool present=FileFindCpp(name,&file,
      FUF_JUST_FILES|FUF_Z_OR_NOT_Z|FUF_SCAN_PARENTS);
  if (found)
    *found=present;
  if (!present)
    return true;
  const auto result=ExeFile(file.full_name);
  Free(file.full_name);
  return result.okay;
}

bool HomeExports(const CHomeExport *exports, unsigned count, const char *decls)
{
  auto *task = CurrentTask();
  CHash *pending = nullptr;
  for (unsigned i = 0; i < count; i++) {
    auto *symbol = reinterpret_cast<CHashExport *>(
        CAlloc(sizeof(CHashExport), task->data_heap));
    if (symbol) {
      auto &hash = symbol->sym.hash;
      hash.next = pending;
      hash.type = HTT_EXPORT_SYS_SYM | HTF_IMM;
      hash.str = StrNew(exports[i].name, task->data_heap);
      symbol->val = reinterpret_cast<uintptr_t>(exports[i].entry);
      pending = &hash;
      if (hash.str)
        continue;
    }
    while (pending) {
      auto *next = pending->next;
      HashDel(pending);
      pending = next;
    }
    return false;
  }
  while (pending) {
    auto *next = pending->next;
    HashAdd(pending, task->hash_table);
    pending = next;
  }
  if (ExePutS(decls, nullptr, CCF_JUST_LOAD).okay)
    return true;

  const uint32_t types[]{HTT_FUN, HTT_EXPORT_SYS_SYM};
  for (unsigned i = 0; i < count; i++) {
    const auto name = exports[i].name;
    for (const auto type : types)
      if (auto *entry = HashSingleTableFind(name, task->hash_table, type)) {
        HashRemove(entry, task->hash_table);
        HashDel(entry);
      }
  }
  return false;
}

extern "C" bool MakeHome(CHashTable *kernel)
{
  bool found;
  if (!HomeInclude("~/MakeHome.HC.Z",&found))
    return false;
  if (found)
    return true;
  if (!HomeInclude("~/HomeLocalize.HC.Z",&found))
    return false;
  if (!found)
    HomeLocalize();
  if (!MakeBoot())
    return false;
  // The reference MakeBoot and MakeUtils both return to /Adam/Opt.
  if (FileFindCpp("/Adam/Opt",nullptr,FUF_JUST_DIRS))
    CdCpp("/Adam/Opt",false);
  if (!HomeInclude("::/Adam/Opt/Utils/HeapLog.HC") ||
      !HomeInclude("::/Adam/Opt/Utils/MemRep.HC", &found))
    return false;
  if (found && !MemRepBind(CurrentTask()->hash_table))
    return false;
  if (!HomeInclude("~/HomeWrappers.HC.Z",&found) || (!found && !HomeWrappers()))
    return false;

  // Native exports live below the Adam source task's compiler headers.
  const char *maps[]{"::/Kernel/Kernel.MAP.Z", "::/Compiler/Compiler.MAP.Z"};
  for (const char *name : maps)
    if (FileFindCpp(name, nullptr, FUF_JUST_FILES))
      MapFileLoad(name, kernel);
  if (!HomeInclude("~/HomeKeyPlugIns.HC.Z",&found) || (!found && !HomeKeyPlugIns()))
    return false;
  if (!HomeInclude("~/HomeSys.HC.Z",&found))
    return false;
  if (!found && (!HomeSysInit() || !StartUpTasks()))
    return false;
  CdCpp("..",false);
  return true;
}
