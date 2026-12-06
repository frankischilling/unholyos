#include "HomeSys.hpp"
#include "Adam/AutoComplete/AutoComplete.hpp"
#include "Adam/DolDoc/DolDoc.hpp"
#include "Compiler/CompilerA.hpp"

extern "C" int64_t HomeOnceJobHC(uint8_t *);

static bool HomeOnceJob(CTask *task)
{
  auto *job=reinterpret_cast<CJob *>(CAlloc(sizeof(CJob),adam_task->data_heap));
  if (!job)
    return false;
  job->job_code=JOBT_CALL;
  job->flags=JOBF_FREE_ON_COMPLETE;
  job->addr=HomeOnceJobHC;
  if (JobPost(job,task))
    return true;
  Free(job);
  return false;
}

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
  const bool started = found ? XTalk(user1, "Cd;#include \"Once\";\n", 0, nullptr)
      : HomeOnceJob(user1);
  if (FileFindCpp(AC_STANDBY, nullptr, FUF_JUST_FILES)) {
    const auto was_silent = SilentCpp(true);
    ACInitCpp("/*;!*/Bible.TXT*");
    SilentCpp(was_silent);
  }
  return started;
}

extern "C" void UserStartUpHC(), SrvStartUpHC();

bool HomeSysInit()
{
  const CHomeExport exports[]{{"UserStartUp", UserStartUpHC},
                              {"SrvStartUp", SrvStartUpHC}};
  return HomeExports(exports, 2,
                     "extern U0 UserStartUp();extern U0 SrvStartUp();");
}
