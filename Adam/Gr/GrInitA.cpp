#include "../../Kernel/KernelB.hpp"
#include "Gr.hpp"

bool GrInitListsReady(CHashTable *table)
{
  const char *names[]{"ST_SPRITE_ELEM_TYPES", "ST_SPRITE_ELEM_CODES"};
  for (const char *name : names) {
    auto *list = reinterpret_cast<const CHashDefineStr *>(
        HashSingleTableFind(name, table, HTT_DEFINE_STR));
    if (!list || list->cnt != SPT_TYPES_NUM || !list->data || !list->sub_idx)
      return false;
  }
  return true;
}
