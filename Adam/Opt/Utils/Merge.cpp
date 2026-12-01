#include "../../ABlkDev/ADskB.hpp"
#include "Diff.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

constexpr uint64_t FUF_DIFF = 2;
constexpr int64_t CDATE_FREQ = 49710;

static CDirEntry *MGFind(const CDirEntry &needle_entry, CDirEntry *haystack_lst)
{
  for (; haystack_lst; haystack_lst = haystack_lst->next)
    if (!StrCmpCpp(reinterpret_cast<const uint8_t *>(needle_entry.name),
                   reinterpret_cast<const uint8_t *>(haystack_lst->name)))
      return haystack_lst;
  return nullptr;
}

static void Merge2(CDirEntry *tmpde1, CDirEntry *tmpde2, uint64_t fuf_flags,
                   int64_t &df_flags)
{
  for (; tmpde1 && !(df_flags & DF_ABORT_ALL_FILES); tmpde1 = tmpde1->next) {
    auto *tmpde = MGFind(*tmpde1, tmpde2);
    const uint64_t name = reinterpret_cast<uintptr_t>(tmpde1->full_name);
    if (!tmpde)
      PrintCpp("$BROWN$Does Not Exist:%s$FG$\n", 1, &name);
    else if (tmpde1->attr & RS_ATTR_DIR)
      Merge2(tmpde1->sub, tmpde->sub, fuf_flags, df_flags);
    else {
      const auto dt1 = int64_t(DateBits(tmpde1->datetime));
      const auto dt2 = int64_t(DateBits(tmpde->datetime));
      const auto delta = dt1 >= dt2 ? uint64_t(dt1) - uint64_t(dt2)
                                    : uint64_t(dt2) - uint64_t(dt1);
      if (delta > CDATE_FREQ * 2) {
        PrintCpp("%s\n", 1, &name);
        if ((fuf_flags & FUF_DIFF) &&
            FilesFindMatch(tmpde1->full_name, FILEMASK_TXT))
          DiffCpp(tmpde->full_name, tmpde1->full_name, &df_flags);
      }
    }
  }
}

extern "C" void MergeCpp(const char *dst_files_find_mask,
                         const char *src_files_find_mask, const char *fu_flags)
{
  const auto flags = FileUtilityFlags("+r", fu_flags);
  if (flags & ~(FUG_FILES_FIND | FUF_DIFF))
    RaiseHolyC(0x465546); // 'FUF'
  PrintWarnCpp("This is based strictly on file dates.\n", 0, nullptr, nullptr);
  auto *tmpde1 = FilesFindCpp(src_files_find_mask, flags & FUG_FILES_FIND);
  auto *tmpde2 = FilesFindCpp(dst_files_find_mask, flags & FUG_FILES_FIND);
  int64_t df_flags = 0;
  Merge2(tmpde1, tmpde2, flags & FUF_DIFF, df_flags);
  DirTreeDelCpp(tmpde1);
  DirTreeDelCpp(tmpde2);
}

extern "C" void NewFilesCpp(const char *files_find_mask, int64_t cdt,
                            const char *fu_flags)
{
  if (!cdt)
    MemCpy(&cdt, SYS_COMPILE_TIME, sizeof(cdt));
  const auto flags = FileUtilityFlags("+r+F", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, flags);
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    if (int64_t(DateBits(tmpde->datetime)) > cdt) {
      const uint64_t name = reinterpret_cast<uintptr_t>(tmpde->full_name);
      PrintCpp("%s\n", 1, &name);
    }
  DirTreeDelCpp(tmpde1);
}
