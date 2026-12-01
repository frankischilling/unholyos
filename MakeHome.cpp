#include "HomeSys.hpp"
#include "Adam/AHash.hpp"
#include "Compiler/CompilerA.hpp"
#include "Kernel/KernelB.hpp"

bool MakeHome(CHashTable *kernel)
{
  // Native exports live below the Adam source task's compiler headers.
  const char *maps[]{"::/Kernel/Kernel.MAP.Z", "::/Compiler/Compiler.MAP.Z"};
  for (const char *name : maps)
    if (FileFindCpp(name, nullptr, FUF_JUST_FILES))
      MapFileLoad(name, kernel);
  CDirEntry home;
  if (FileFindCpp("~/HomeSys.HC.Z", &home,
                  FUF_JUST_FILES | FUF_Z_OR_NOT_Z | FUF_SCAN_PARENTS)) {
    const auto result = ExeFile(home.full_name);
    Free(home.full_name);
    if (result.okay)
      CdCpp("..", false);
    return result.okay;
  }
  return HomeSysInit() && StartUpTasks();
}
