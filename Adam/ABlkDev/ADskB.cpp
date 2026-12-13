#include "ADskB.hpp"
#include "../../Kernel/Compress.hpp"

constexpr size_t CDIR_START = offsetof(CDirEntry, attr);
constexpr size_t CDIR_SIZE = sizeof(CDirEntry) - CDIR_START;
static_assert(CDIR_SIZE == 64 && CDIR_SIZE == sizeof(CRedSeaDirEntry));

extern "C" uint64_t CeilU64Cpp(uint64_t num, uint64_t to);

extern "C" size_t DirTreeSerializeSizeCpp(const CDirEntry *tmpde)
{
  size_t res = 1;
  for (; tmpde; tmpde = tmpde->next) {
    res += CDIR_SIZE + 1;
    if (tmpde->attr & RS_ATTR_DIR)
      res += DirTreeSerializeSizeCpp(tmpde->sub);
  }
  return res;
}

extern "C" size_t DirTreeSerializeFillCpp(const CDirEntry *tmpde, uint8_t *dst)
{
  auto *start = dst;
  for (; tmpde; tmpde = tmpde->next) {
    *dst++ = 1;
    MemCpy(dst, reinterpret_cast<const uint8_t *>(tmpde) + CDIR_START,
           CDIR_SIZE);
    dst += CDIR_SIZE;
    if (tmpde->attr & RS_ATTR_DIR)
      dst += DirTreeSerializeFillCpp(tmpde->sub, dst);
  }
  *dst++ = 0;
  return dst - start;
}

extern "C" uint8_t *DirTreeSerializeCpp(const CDirEntry *tmpde, int64_t *_size)
{
  size_t size = DirTreeSerializeSizeCpp(tmpde);
  auto *buf = MAlloc(size, CurrentTask()->data_heap);
  if (!buf)
    return nullptr;
  DirTreeSerializeFillCpp(tmpde, buf);
  if (_size)
    *_size = size;
  return buf;
}

extern "C" const uint8_t *DirTreeUnserialize2Cpp(const uint8_t *src,
                                                 CDirEntry **tmpde)
{
  while (*src++) {
    auto *tmpde1 = reinterpret_cast<CDirEntry *>(
        CAlloc(sizeof(CDirEntry), CurrentTask()->data_heap));
    if (!tmpde1)
      return nullptr;
    *tmpde = tmpde1;
    MemCpy(reinterpret_cast<uint8_t *>(tmpde1) + CDIR_START, src, CDIR_SIZE);
    src += CDIR_SIZE;
    if (tmpde1->attr & RS_ATTR_DIR) {
      src = DirTreeUnserialize2Cpp(src, &tmpde1->sub);
      if (!src)
        return nullptr;
    }
    tmpde = &tmpde1->next;
  }
  *tmpde = nullptr;
  return src;
}

extern "C" CDirEntry *DirTreeUnserializeCpp(const uint8_t *src)
{
  CDirEntry *tmpde = nullptr;
  if (src && DirTreeUnserialize2Cpp(src, &tmpde))
    return tmpde;
  DirTreeDelCpp(tmpde);
  return nullptr;
}

extern "C" void FOFlattenCpp(CDirEntry *tmpde, CDirEntry **a, int64_t *i)
{
  while (tmpde) {
    auto *tmpde1 = tmpde->next;
    if (tmpde->attr & RS_ATTR_DIR) {
      FOFlattenCpp(tmpde->sub, a, i);
      DirEntryDelCpp(tmpde);
    } else {
      a[*i] = tmpde;
      (*i)++;
    }
    tmpde = tmpde1;
  }
}

uint64_t FileUtilityFlags(const char *dft, const char *fu_flags)
{
  uint64_t flags = 0;
  auto *list =
      reinterpret_cast<const uint8_t *>(DefineCpp("ST_FILE_UTIL_FLAGS"));
  ScanFlagsCpp(reinterpret_cast<uint8_t *>(&flags), list, dft);
  ScanFlagsCpp(reinterpret_cast<uint8_t *>(&flags), list, fu_flags);
  return flags;
}

uint64_t FileEntrySize(const CDirEntry &de, const uint64_t *flags)
{
  if (de.size && (*flags & FUF_EXPAND) && !(de.attr & RS_ATTR_DIR) &&
      (FileAttrCpp(de.name, 0) & RS_ATTR_COMPRESSED)) {
    uint8_t buf[BLK_SIZE];
    auto *dv = Let2DrvCpp(*de.full_name, false);
    if (dv && BlkReadCpp(dv, buf, Clus2BlkCpp(dv, de.clus), 1)) {
      CArcCompress arc;
      MemCpy(&arc, buf, sizeof(arc));
      return arc.expanded_size;
    }
  }
  return de.size;
}

extern "C" uint64_t Size1Cpp(CDirEntry *tmpde, const uint64_t *_fuf_flags,
                             uint64_t round_to)
{
  uint64_t res = 0;
  for (; tmpde; tmpde = tmpde->next) {
    uint64_t size = FileEntrySize(*tmpde, _fuf_flags);
    if (round_to)
      size = CeilU64Cpp(tmpde->size, round_to);
    if (tmpde->attr & RS_ATTR_DIR)
      size += Size1Cpp(tmpde->sub, _fuf_flags, round_to);
    tmpde->user_data = size;
    res += size;
  }
  return res;
}

extern "C" uint64_t SizeCpp(const char *files_find_mask, const char *fu_flags,
                            uint64_t round_to)
{
  auto flags = FileUtilityFlags("+r", fu_flags);
  auto *tmpde = FilesFindCpp(files_find_mask, flags & FUG_FILES_FIND);
  flags &= FUF_EXPAND;
  auto res = Size1Cpp(tmpde, &flags, round_to);
  DirTreeDelCpp(tmpde);
  return res;
}

extern "C" uint64_t FileCntCpp(const CDirEntry *tmpde)
{
  uint64_t cnt = 0;
  for (; tmpde; tmpde = tmpde->next)
    cnt += (tmpde->attr & RS_ATTR_DIR) ? FileCntCpp(tmpde->sub) : 1;
  return cnt;
}

extern "C" uint64_t FFCpp(const char *files_find_mask, const char *fu_flags)
{
  auto *tmpde1 =
      FilesFindCpp(files_find_mask, FileUtilityFlags("+r+f+F", fu_flags));
  uint64_t cnt = 0;
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next) {
    PutFileLinkCpp(tmpde->full_name, nullptr, 0, false);
    PutS("\n");
    cnt++;
  }
  DirTreeDelCpp(tmpde1);
  return cnt;
}

extern "C" uint64_t ZipCpp(const char *files_find_mask, const char *fu_flags)
{
  auto *tmpde1 =
      FilesFindCpp(files_find_mask, FileUtilityFlags("+r+f+F+O", fu_flags));
  uint64_t res = 0;
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    if (!IsDotZCpp(tmpde->full_name)) {
      uint64_t arg = reinterpret_cast<uintptr_t>(tmpde->full_name);
      if (auto *st = StrPrintJoin(nullptr, "%s.Z", 1, &arg)) {
        res += MoveCpp(tmpde->full_name, st);
        Free(st);
      }
    }
  DirTreeDelCpp(tmpde1);
  return res;
}

extern "C" uint64_t UnzipCpp(const char *files_find_mask, const char *fu_flags)
{
  auto *tmpde1 =
      FilesFindCpp(files_find_mask, FileUtilityFlags("+r+f+F+O", fu_flags));
  uint64_t res = 0;
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    if (IsDotZCpp(tmpde->full_name)) {
      if (auto *st = StrNew(tmpde->full_name, CurrentTask()->data_heap)) {
        StrLastRemCpp(st, reinterpret_cast<const uint8_t *>("."), nullptr);
        res += MoveCpp(tmpde->full_name, st);
        Free(st);
      }
    }
  DirTreeDelCpp(tmpde1);
  return res;
}
