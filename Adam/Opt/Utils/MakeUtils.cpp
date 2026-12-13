#include "../../../HomeSys.hpp"
#include "../../MakeAdam.hpp"

// Adam/Opt/Utils/MakeUtils.HC by Terry A. Davis.
bool MakeUtils()
{
  // Some boot tests ship just the parent directory.
  if (!FileFindCpp("/Adam/Opt/Utils", nullptr, FUF_JUST_DIRS))
    return !FileFindCpp("/Adam/Opt", nullptr, FUF_JUST_DIRS) ||
           CdCpp("/Adam/Opt", false);
  if (!CdCpp("/Adam/Opt/Utils", false))
    return false;

  // The other utilities already have native declarations. These two
  // source files supply the records, globals and help links for Adam.
  auto *table = CurrentTask()->hash_table;
  bool found;
  const bool loaded = HomeInclude("::/Adam/Opt/Utils/HeapLog.HC", &found) &&
                      (!found || HeapLogBind(table)) &&
                      HomeInclude("::/Adam/Opt/Utils/MemRep.HC", &found) &&
                      (!found || MemRepBind(table));
  return CdCpp("..", false) && loaded;
}
