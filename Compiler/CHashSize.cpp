#include "../Kernel/KernelB.hpp"

// TempleOS Compiler/CHash.HC, HashEntrySize by Terry A. Davis.
extern "C" int64_t HashEntrySizeCpp(const CHash &entry)
{
  const auto type=entry.type&HTG_TYPE_MASK;
  switch (type&(0-type)) {
  case HTT_DEFINE_STR:
    return MSize(reinterpret_cast<const CHashDefineStr &>(entry).data);
  case HTT_GLBL_VAR:
    return reinterpret_cast<const CHashGlblVar &>(entry).size;
  case HTT_CLASS:
  case HTT_INTERNAL_TYPE:
    return reinterpret_cast<const CHashClass &>(entry).size;
  case HTT_FUN: {
    const auto *dbg=static_cast<const CDbgInfo *>(
        reinterpret_cast<const CHashSrcSym &>(entry).dbg_info);
    if (dbg && dbg->max_line>=dbg->min_line)
      return int64_t(dbg->body[dbg->max_line+1-dbg->min_line])-dbg->body[0];
    return -1;
  }
  case HTT_MODULE:
    if (!StrCmpCpp(reinterpret_cast<const uint8_t *>(entry.str),
                  reinterpret_cast<const uint8_t *>("/Kernel/Kernel"))) {
      const auto *header=reinterpret_cast<const CBinFile *>(uintptr_t(SYS_KERNEL)-
                                                           sizeof(CBinFile));
      return header->file_size;
    }
    [[fallthrough]];
  case HTT_FILE:
    return MSize(reinterpret_cast<const void *>(
        reinterpret_cast<const CHashGeneric &>(entry).user_data0));
  case HTT_WORD:
    return StrLen(entry.str);
  default:
    return -1;
  }
}
