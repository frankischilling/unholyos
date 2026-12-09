#pragma once

#include "KernelB.hpp"

static inline bool IsImport(uint8_t type)
{
  return type >= IET_REL_I0 && type <= IET_IMM_I64;
}

static inline bool IsExport(uint8_t type)
{
  return type >= IET_REL32_EXPORT && type <= IET_IMM64_EXPORT;
}

static inline bool IsHeap(uint8_t type)
{
  return type >= IET_CODE_HEAP && type <= IET_ZEROED_DATA_HEAP;
}

static inline unsigned ImportWidth(uint8_t type)
{
  return type < 4 ? 0 : 1U << (type / 2 - 2);
}

static inline uint64_t ReadWidth(const uint8_t *ptr, size_t width)
{
  uint64_t value = 0;
  MemCpy(&value, ptr, width);
  return value;
}

template<typename Record, typename Visit>
bool LoadPatchRecords(const uint8_t *image, const CBinFile &header, Visit visit,
                      bool allow_tail_abs = false)
{
  size_t payload = header.patch_table_offset - BIN_HEADER_SIZE;
  auto *p = image + header.patch_table_offset;
  const auto *end = image + header.file_size;
  bool in_import = false;
  while (p < end) {
    if (*p == IET_END)
      return true;
    if (end - p < 6)
      return false;
    Record rec{};
    rec.raw = p;
    rec.type = *p++;
    rec.value = ReadWidth(p, sizeof(uint32_t));
    p += sizeof(uint32_t);
    rec.name = reinterpret_cast<const char *>(p);
    while (p < end && *p)
      p++;
    if (p == end)
      return false;
    p++;

    if (IsImport(rec.type)) {
      if ((!*rec.name && !in_import) || rec.value > payload ||
          ImportWidth(rec.type) > payload - rec.value)
        return false;
      in_import = true;
    } else {
      in_import = false;
      if (IsExport(rec.type)) {
        if (!*rec.name || (!(rec.type & 1) && rec.value > payload))
          return false;
      } else if (rec.type == IET_MAIN) {
        if (rec.value >= payload)
          return false;
      } else {
        if (rec.type != IET_ABS_ADDR && !IsHeap(rec.type))
          return false;
        size_t width = rec.type >= IET_DATA_HEAP ? 8 : 4;
        if (IsHeap(rec.type)) {
          if (size_t(end - p) < width)
            return false;
          rec.bytes = ReadWidth(p, width);
          if (rec.bytes >> (width * 8 - 1))
            return false;
          p += width;
        }
        if (rec.value > size_t(end - p) / sizeof(uint32_t))
          return false;
        rec.offsets = p;
        // An absolute relocation can start in the last bytes of the payload.
        // The four-byte addition then reaches the patch table header.
        const size_t limit = rec.type == IET_ABS_ADDR && allow_tail_abs
            ? header.file_size - BIN_HEADER_SIZE : payload;
        for (uint32_t i = 0; i < rec.value; i++) {
          size_t target = ReadWidth(p, sizeof(uint32_t));
          if (target >= payload || width > limit - target)
            return false;
          p += sizeof(uint32_t);
        }
      }
    }
    if (!visit(rec))
      return false;
  }
  return false;
}
