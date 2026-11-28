#include "Adam/AHash.hpp"
#include "Kernel/KernelB.hpp"

bool MakeHome(CHashTable *kernel)
{
  // Native exports live below the Adam source task's compiler headers.
  const char *maps[]{"::/Kernel/Kernel.MAP.Z", "::/Compiler/Compiler.MAP.Z"};
  for (const char *name : maps)
    if (FileFindCpp(name, nullptr, FUF_JUST_FILES))
      MapFileLoad(name, kernel);
  return StartUpTasks();
}
