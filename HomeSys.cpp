#include "HomeSys.hpp"
#include "Adam/AutoComplete/AutoComplete.hpp"
#include "Adam/DolDoc/DolDoc.hpp"
#include "Compiler/CompilerA.hpp"

extern "C" void UserStartUpCpp()
{
  auto *task = CurrentTask();
  if (!task->cur_dv)
    task->cur_dv = adam_task->cur_dv;
  if (task->cur_dv && !FsIsDir(*task->cur_dv, task->cur_dir)) {
    auto *path = StrNew("/", task->data_heap);
    if (path) {
      Free(task->cur_dir);
      task->cur_dir = path;
    }
  }
  DocTermNewCpp();
  if (!DocPut())
    return;
  WinHorzCpp(1, TEXT_COLS - 2, task);
  WinVertCpp(2, TEXT_ROWS - 2, task);
  TypeCpp("::/Doc/Start.DD", 1);
  task->display_flags |= DISPLAYF_SHOW;
  WinToTopCpp(task, false);
  WinZBufUpdateCpp();
  DirCpp("*", false);
}

extern "C" void SrvStartUpCpp()
{
  auto *task = CurrentTask();
  DocTermNewCpp();
  WinHorzCpp(task->win_left, TEXT_COLS - 2, task);
  WinVertCpp(task->win_top, TEXT_ROWS - 2, task);
  task->display_flags |= DISPLAYF_SHOW;
  WinToTopCpp(task, false);
  WinZBufUpdateCpp();
}

bool StartUpTasks()
{
  auto *user1 = UserCpp(nullptr, 0, nullptr);
  if (!user1)
    return false;
  TaskWaitCpp(user1, true);
  if (!TaskValidateCpp(user1))
    return false;
  auto *user2 = UserCpp(nullptr, 0, nullptr);
  if (!user2)
    return false;
  TaskWaitCpp(user2, true);
  if (!TaskValidateCpp(user2))
    return false;
  WinToTopCpp(user1, false);
  WinTileVertCpp();
  WinZBufUpdateCpp();
  auto *path = FileNameAbs("Once.HC.Z", *user1);
  auto *dv = path && *path && path[1] == ':' ? PathDrive(*user1, path[0])
                                             : nullptr;
  CRedSeaDirEntry entry;
  size_t prefix;
  const bool found = dv && FsFileLookup(*dv, path + 2, true, true, entry, prefix);
  Free(path);
  const bool started = !found || XTalk(user1, "Cd;#include \"Once\";\n", 0, nullptr);
  if (found && FileFindCpp(AC_STANDBY, nullptr, FUF_JUST_FILES)) {
    auto *task = CurrentTask();
    bool was_silent = task->display_flags & DISPLAYF_SILENT;
    task->display_flags |= DISPLAYF_SILENT;
    ACInitCpp("/*;!*/Bible.TXT*");
    if (!was_silent)
      task->display_flags &= ~DISPLAYF_SILENT;
  }
  return started;
}

extern "C" void UserStartUpHC(), SrvStartUpHC();

bool HomeSysInit()
{
  auto *task = CurrentTask();
  const char *names[]{"UserStartUp", "SrvStartUp"};
  void (*entries[])(){UserStartUpHC, SrvStartUpHC};
  CHashExport *symbols[2]{};
  for (unsigned i = 0; i < 2; ++i) {
    auto *symbol = reinterpret_cast<CHashExport *>(
        CAlloc(sizeof(CHashExport), task->data_heap));
    symbols[i] = symbol;
    if (symbol) {
      symbol->sym.hash.type = HTT_EXPORT_SYS_SYM | HTF_IMM;
      symbol->sym.hash.str = StrNew(names[i], task->data_heap);
      symbol->val = reinterpret_cast<uintptr_t>(entries[i]);
    }
    if (!symbol || !symbol->sym.hash.str) {
      for (auto *pending : symbols)
        if (pending)
          HashDel(&pending->sym.hash);
      return false;
    }
  }
  for (auto *symbol : symbols)
    HashAdd(&symbol->sym.hash, task->hash_table);

  const auto result = ExePutS("extern U0 UserStartUp();extern U0 SrvStartUp();",
                             nullptr, CCF_JUST_LOAD);
  if (result.okay)
    return true;

  for (auto *symbol : symbols) {
    auto &hash = symbol->sym.hash;
    if (auto *fun = HashSingleTableFind(hash.str, task->hash_table, HTT_FUN)) {
      HashRemove(fun, task->hash_table);
      HashDel(fun);
    }
    HashRemove(&hash, task->hash_table);
    HashDel(&hash);
  }
  return false;
}
