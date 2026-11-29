#include "../../Kernel/KernelB.hpp"
#include "../../Kernel/Compress.hpp"
#include "GrExt.hpp"

constexpr size_t MV_FILE_MAX = 0x007FF000;
// GR_FILE_MAX uses the pinned HolyC CArcCtrl size to decide when to split.
constexpr size_t GR_FILE_MAX = offsetof(CDC, palette) +
                               COLORS_NUM * sizeof(CBGR48) +
                               19 * 8 + ARC_TABLE_SIZE * (16 + 8) +
                               GR_WIDTH * GR_HEIGHT;
static_assert(GR_FILE_MAX == 405816);

extern "C" int64_t GR2MVCpp(const char *print_fmt, const char *files_find_mask,
                            const char *fu_flags)
{
  if (!print_fmt || !files_find_mask)
    return 0;
  uint64_t flags = FUF_FLATTEN_TREE | FUF_JUST_FILES;
  ScanFlagsCpp(reinterpret_cast<uint8_t *>(&flags),
               reinterpret_cast<const uint8_t *>(DefineCpp("ST_FILE_UTIL_FLAGS")),
               fu_flags);
  auto *files = FilesFindCpp(files_find_mask, flags & FUG_FILES_FIND);
  auto &progress = sys_progresses[0];
  progress.max = LinkedLstCntCpp(files);
  auto *dc_base = progress.max ? DCNewCpp(GR_WIDTH, GR_HEIGHT, nullptr, false)
                               : nullptr;
  auto *base = dc_base ? MAllocCpp(MV_FILE_MAX, nullptr) : nullptr;
  auto *entry = files, *first = files;
  size_t used = 0;
  uint64_t file_num = 0;
  auto write = [&]() {
    auto *name = MStrPrintCpp(print_fmt, 1, &file_num);
    auto clus = name ? FileWriteCpp(name, base, used, 0, 0) : 0;
    Free(name);
    if (!clus || clus == INVALID_CLUS)
      return false;
    ++file_num;
    used = 0;
    if (flags & FUF_DEL) {
      auto old_silent = SilentCpp(true);
      for (; first != entry; first = first->next)
        DelCpp(first->full_name, false, false, true);
      SilentCpp(old_silent);
    }
    return true;
  };
  if (base) {
    for (; entry; entry = entry->next) {
      auto *dc = GRReadCpp(entry->full_name, nullptr);
      if (!dc)
        break;
      GrBlotCpp(dc_base, dc->x0, dc->y0, dc);
      if (used + GR_FILE_MAX > MV_FILE_MAX) {
        auto cdt = dc->cdt;
        DCDelCpp(dc);
        if (!write())
          break;
        dc = DCCopyCpp(dc_base, nullptr);
        if (!dc)
          break;
        dc->cdt = cdt;
      }
      int64_t size;
      auto *src = DCSaveCpp(dc, &size, DCSF_COMPRESSED);
      DCDelCpp(dc);
      if (!src || uint64_t(size) > MV_FILE_MAX - used) {
        Free(src);
        break;
      }
      MemCpy(base + used, src, size);
      used += size;
      Free(src);
      ++progress.val;
    }
    if (!entry && used)
      write();
  }
  Free(base);
  progress.val = progress.max = 0;
  DirTreeDelCpp(files);
  DCDelCpp(dc_base);
  return file_num;
}

static constexpr uint64_t F64_SIGN = uint64_t{1} << 63;

static bool SndTimeLess(uint64_t a, uint64_t b)
{
  constexpr uint64_t infinity = 0x7FF0000000000000;
  auto am = a & ~F64_SIGN, bm = b & ~F64_SIGN;
  if (am > infinity || bm > infinity || !(am | bm))
    return false;
  if ((a ^ b) & F64_SIGN)
    return a & F64_SIGN;
  return a & F64_SIGN ? am > bm : am < bm;
}

extern "C" void SndShiftCpp(CSndData *head, uint64_t dt)
{
  if (dt & ~F64_SIGN) {
    auto *tmpsd = head->next;
    while (tmpsd != head) {
      auto *tmp = tmpsd->next;
      tmpsd->tS = F64AddBits(tmpsd->tS, dt ^ F64_SIGN);
      if (SndTimeLess(tmpsd->tS, tmpsd->last->tS)) {
        QueRem(*tmpsd);
        Free(tmpsd);
      }
      tmpsd = tmp;
    }
  }
}

extern "C" int64_t AUWriteCpp(const char *filename, CSndData *head,
                             uint64_t t0_now, uint64_t t0_tS)
{
  size_t cnt = 1;
  for (auto *tmpsd = head->next; tmpsd != head; tmpsd = tmpsd->next)
    cnt++;
  size_t size = cnt * sizeof(CAUData);
  auto *st = ExtDftCpp(filename, "AU");
  auto *base = reinterpret_cast<CAUData *>(
      MAlloc(size, CurrentTask()->data_heap));
  if (!st || !base) {
    Free(st);
    Free(base);
    return 0;
  }
  auto *dst = base;
  auto *tmpsd = head;
  do {
    auto dt = F64AddBits(tmpsd->tS, t0_tS ^ F64_SIGN);
    dst->cdt = t0_now + F64ToI64(F64MulBits(F64FromI64(49710), dt), 0xC00);
    dst->ona = tmpsd->ona;
    dst++;
    tmpsd = tmpsd->next;
  } while (tmpsd != head);
  FileWriteCpp(st, reinterpret_cast<uint8_t *>(base), size, 0, 0);
  Free(base);
  Free(st);
  return size;
}
