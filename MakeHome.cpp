#include "HomeSys.hpp"
#include "Adam/AHash.hpp"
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
  // The reference MakeBoot and MakeUtils both return to /Adam/Opt.
  if (FileFindCpp("/Adam/Opt",nullptr,FUF_JUST_DIRS))
    CdCpp("/Adam/Opt",false);
  if (!HomeInclude("~/HomeWrappers.HC.Z"))
    return false;

  // Native exports live below the Adam source task's compiler headers.
  const char *maps[]{"::/Kernel/Kernel.MAP.Z", "::/Compiler/Compiler.MAP.Z"};
  for (const char *name : maps)
    if (FileFindCpp(name, nullptr, FUF_JUST_FILES))
      MapFileLoad(name, kernel);
  if (!HomeInclude("~/HomeKeyPlugIns.HC.Z") ||
      !HomeInclude("~/HomeSys.HC.Z",&found))
    return false;
  if (!found && (!HomeSysInit() || !StartUpTasks()))
    return false;
  CdCpp("..",false);
  return true;
}
