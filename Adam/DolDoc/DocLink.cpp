#include "DolDoc.hpp"
#include "../God/GodBible.hpp"
#include "../../Compiler/CompilerA.hpp"

extern "C" void DocEdHC(), DocEntryRunHC(), DocWriteHC(), DocLinkChkTypeHC();
extern "C" void DocFileReadHC();

extern "C" char *DocEntryLinkCpp(CDoc *doc, CDocEntryBase *entry)
{
  if (!doc || !entry || !(entry->de_flags & DOCEF_LINK))
    return nullptr;
  const char *st = nullptr;
  if (entry->de_flags & DOCEF_AUX_STR)
    st = reinterpret_cast<const CDocEntry *>(entry)->aux_str;
  else if (entry->de_flags & DOCEF_TAG)
    st = entry->tag;
  return st ? StrNew(st, MemTaskHeap(doc->mem_task)) : nullptr;
}

[[gnu::noinline]] static const char *DocLinkBaseName(const char *filename)
{
  const char *base=filename;
  for (; *filename; filename++)
    if (*filename=='/')
      base=filename+1;
  return base;
}

bool DocNativeSource(const char *filename)
{
  const auto *ext = FileExtDot(DocLinkBaseName(filename));
  if (!ext)
    return false;
  const char *types[]{".cpp", ".hpp", ".asm", ".inc"};
  for (const char *type : types)
    if (!StrNICmpCpp(ext, type, 4))
      return !ext[4] || !StrNICmpCpp(ext + 4, ".Z", 3);
  return false;
}

extern "C" CDoc *DocFileReadCpp(const char *filename, uint64_t flags,
                                 uint64_t *found)
{
  constexpr auto find_parents = FUF_JUST_FILES | FUF_Z_OR_NOT_Z |
                                FUF_SCAN_PARENTS;
  const bool bail = *found & EDF_BAIL;
  *found = FileFindCpp(filename, nullptr, bail ? find_parents : FUF_JUST_FILES)
      ? 1 : !bail && FileFindCpp(filename, nullptr, find_parents) ? 2 : 0;
  return DocReadCpp(filename, flags);
}

bool DocFileEd(int64_t type, const char *filename, const char *needle,
               int64_t *num, int64_t edf_dof_flags)
{
  const bool in_memory = LK_DOC <= type && type <= LK_DOC_LINE;
  uint64_t flags = 0;
  // The four in-memory link kinds follow the file-kind ordering.
  if (in_memory)
    type = type - LK_DOC + LK_FILE;
  else if (LK_PLAIN <= type && type <= LK_BIBLE_FIND) {
    flags = DOCF_PLAIN_TEXT | DOCF_NO_CURSOR;
    if (type != LK_BIBLE_FIND)
      type = type == LK_PLAIN ? LK_FILE : type - LK_PLAIN_FIND + LK_FILE_FIND;
  }
  auto *task = CurrentTask();
  const auto old_border_src = task->border_src;
  bool res = true, other_found = false;
  CDoc *doc;
  if (in_memory) {
    doc = reinterpret_cast<CDoc *>(Str2I64Cpp(filename, 10, nullptr));
    if (!ChkPtrRange(doc, sizeof(*doc)))
      return false;
  } else {
    if (!FileNameChk(DocLinkBaseName(filename)))
      return false;
    if (DocNativeSource(filename))
      flags |= DOCF_PLAIN_TEXT | DOCF_NO_CURSOR;
    const auto old_silent = SilentCpp(true);
    uint64_t found = edf_dof_flags, loaded;
    const bool okay = CallHolyC3Checked(reinterpret_cast<uintptr_t>(DocFileReadHC),
        reinterpret_cast<uintptr_t>(filename), flags | DOCF_ALLOW_UNDO,
        reinterpret_cast<uintptr_t>(&found), &loaded);
    SilentCpp(old_silent);
    if (!okay)
      return false;
    res = found == 1;
    other_found = found == 2;
    doc = reinterpret_cast<CDoc *>(loaded);
    if (doc) {
      doc->desc = 0x74696445; // Edit
      task->border_src = BDS_ED_FILENAME_DRV;
    }
  }
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  if (edf_dof_flags & EDF_COLLAPSE)
    DocCollapseCpp(true, doc);
  else if (edf_dof_flags & EDF_UNCOLLAPSE)
    DocCollapseCpp(false, doc);
  if (res || other_found)
    switch (type) {
    case LK_FILE_LINE:   res = DocGoToLineCpp(doc, *num); break;
    case LK_FILE_ANCHOR: res = DocAnchorFindCpp(doc, needle); break;
    case LK_FILE_FIND:   res = DocFindCpp(doc, INT64_MIN, needle, *num); break;
    case LK_BIBLE_FIND:  res = DocFindCpp(doc, *num, needle, 1); break;
    default:             DocCenterCpp(doc, RECALCt_NORMAL); break;
    }
  *num = doc->cur_entry->y + 1;
  if (edf_dof_flags & EDF_WAS_WRITE)
    res = false;
  if (!(edf_dof_flags & EDF_BAIL)) {
    auto *old_dirc = doc->filename.dirc;
    doc->filename.dirc = *doc->filename.name
        ? DirContextNewCpp(doc->filename.name, false, false, false) : nullptr;
    const auto arg = reinterpret_cast<uintptr_t>(doc);
    uint64_t accepted;
    bool okay = CallHolyC2Checked(reinterpret_cast<uintptr_t>(DocEdHC), arg,
                                  edf_dof_flags | DOF_DONT_HOME, &accepted);
    if (okay && accepted) {
      DocLock(*doc);
      uint64_t action;
      if (doc->cur_entry != &doc->head)
        okay = CallHolyC4Checked(reinterpret_cast<uintptr_t>(DocEntryRunHC),
                                 arg, reinterpret_cast<uintptr_t>(doc->cur_entry),
                                 true, 0, &action);
      DocUnlock(*doc);
      if (okay && !in_memory) {
        okay = CallHolyC2Checked(reinterpret_cast<uintptr_t>(DocWriteHC),
                                 arg, 0, &action);
        if (edf_dof_flags & EDF_WAS_WRITE)
          res = okay;
      }
    }
    if (!okay)
      res = false;
    DirContextDelCpp(doc->filename.dirc, true);
    doc->filename.dirc = old_dirc;
  }
  if (!in_memory)
    DocDelCpp(doc);
  task->border_src = old_border_src;
  return res;
}

extern "C" uint64_t DocFileEdCpp(int64_t type, const char *filename,
                                 const char *needle, int64_t *num, int64_t flags)
{
  return DocFileEd(type,filename,needle,num,flags);
}

extern "C" int64_t EdLinkCvtCpp(const char *link_st, char **_filename,
                               char **_needle_str, int64_t *_num,
                               int64_t edf_dof_flags)
{
  auto *task = CurrentTask();
  char *filename = nullptr, *needle_str = nullptr;
  int64_t num = 1, res = -1;
  if (!link_st || !*link_st)
    link_st = edf_dof_flags & EDF_BAIL ? nullptr : blkdev.tmp_filename;
  auto *st = link_st ? StrNew(link_st, task->data_heap) : nullptr;
  if (st) {
    char *filename2 = st;
    res = LK_FILE;
    if (StrLen(st) > 3 && st[2] == ':') {
      constexpr const char *types[]{
          "FI", "FA", "FF", "FL", "MN", "PI", "PF", "PL", "BF", "DN",
          "HI", "AD", "AI", "AA", "AF", "AL"};
      res = -1;
      for (size_t i = 0; i < sizeof(types) / sizeof(*types); i++)
        if (!StrNICmpCpp(types[i], st, 2)) {
          res = i;
          break;
        }
      filename2 = st + 3;
      if (res == LK_MAN_PAGE) {
        auto *sym = HashSourceSymbol(
            HashFind(filename2, task->hash_table, HTG_SRC_SYM));
        res = sym && sym->src_link && *sym->src_link
                  ? EdLinkCvtCpp(sym->src_link, &filename, &needle_str, &num,
                                 edf_dof_flags)
                  : -1;
        filename2 = nullptr;
      }
      switch (res) {
      case LK_ADDR: {
        int64_t count = DFT_ADDR_LINK_BIN_SIZE;
        if (auto *ptr = StrLastOccCpp(filename2,
                                      reinterpret_cast<const uint8_t *>(","))) {
          *ptr++ = 0;
          count = Str2I64Cpp(ptr, 10, nullptr);
        }
        const uint64_t arg = reinterpret_cast<uintptr_t>(filename2);
        auto *expr = MStrPrintCpp("%s;", 1, &arg);
        res = -1;
        filename2 = nullptr;
        if (!expr)
          break;
        const auto result = ExePutS(expr, nullptr, 0);
        Free(expr);
        constexpr int64_t brk = 0x6B61657242; // Break
        if (result.exception && result.exception != COMPILER_ERROR &&
            result.exception != brk) {
          Free(st);
          RethrowHolyC();
        }
        if (auto *link = SrcEdLink(result.value, count)) {
          res = EdLinkCvtCpp(link, &filename, &needle_str, &num, edf_dof_flags);
          Free(link);
        }
        break;
      }
      case LK_BIBLE_FIND: {
        if (auto *ptr = StrLastOccCpp(filename2,
                                      reinterpret_cast<const uint8_t *>(","))) {
          *ptr++ = 0;
          for (auto *end = ptr; *end; end++)
            if (*end == '-') {
              *end = 0;
              break;
            }
          needle_str = StrNew(ptr, task->data_heap);
        }
        const auto book = DefineMatchCpp(reinterpret_cast<const uint8_t *>(filename2),
                                         "ST_BIBLE_BOOKS", 1); // LMF_IGNORE_CASE
        if (book < 0)
          res = -1;
        else {
          num = Str2I64Cpp(DefineSubCpp(book, "ST_BIBLE_BOOK_LINES"), 10, nullptr);
          filename = FileNameAbs(BIBLE_FILENAME, *task, FUF_Z_OR_NOT_Z);
        }
        filename2 = nullptr;
        break;
      }
      case LK_HELP_INDEX:
        filename = StrNew(filename2, task->data_heap);
        filename2 = nullptr;
        break;
      case LK_DEF:
        num = -1;
        if (auto *ptr = StrLastOccCpp(filename2,
                                    reinterpret_cast<const uint8_t *>(","))) {
          *ptr++ = 0;
          num = Str2I64Cpp(ptr, 10, nullptr);
        }
        filename = StrNew(filename2, task->data_heap);
        filename2 = nullptr;
        break;
      case LK_FILE_LINE:
      case LK_PLAIN_LINE:
      case LK_DOC_LINE:
      case LK_FILE_ANCHOR:
      case LK_DOC_ANCHOR:
      case LK_FILE_FIND:
      case LK_PLAIN_FIND:
      case LK_DOC_FIND:
        if (filename2) {
          auto *ptr = StrLastOccCpp(filename2,
                                    reinterpret_cast<const uint8_t *>(","));
          if (!ptr)
            break;
          *ptr++ = 0;
          if (res == LK_FILE_LINE || res == LK_PLAIN_LINE || res == LK_DOC_LINE)
            num = Str2I64Cpp(ptr, 10, nullptr);
          else {
            needle_str = StrNew(ptr, task->data_heap);
            if (needle_str && res != LK_FILE_ANCHOR && res != LK_DOC_ANCHOR)
              if (auto *suffix = StrLastOccCpp(
                      needle_str, reinterpret_cast<const uint8_t *>(":"))) {
                *suffix++ = 0;
                num = Str2I64Cpp(suffix, 10, nullptr);
              }
          }
        }
        break;
      }
    }
    if (res >= 0 && filename2)
      filename = LK_DOC <= res && res <= LK_DOC_LINE
                     ? StrNew(filename2, task->data_heap)
                     : FileNameAbs(filename2, *task, FUF_Z_OR_NOT_Z);
    Free(st);
  }
  if (_filename)
    *_filename = filename;
  else
    Free(filename);
  if (_needle_str)
    *_needle_str = needle_str;
  else
    Free(needle_str);
  if (_num)
    *_num = num;
  return res;
}

extern "C" bool DocLinkChkTypeCpp(const char *link_st)
{
  char *filename = nullptr;
  bool res = false;
  switch (EdLinkCvtCpp(link_st, &filename, nullptr, nullptr, 0)) {
  case -1:
    break;
  case LK_FILE_LINE:
  case LK_PLAIN_LINE:
  case LK_FILE:
    res = FileFindCpp(filename, nullptr,
                      FUF_JUST_FILES | FUF_Z_OR_NOT_Z | FUF_SCAN_PARENTS);
    break;
  case LK_BIBLE_FIND: {
    if (auto *st = StrNew(link_st + 3, CurrentTask()->data_heap)) {
      if (auto *comma = StrLastOccCpp(st, reinterpret_cast<const uint8_t *>(",")))
        *comma = 0;
      res = DefineMatchCpp(reinterpret_cast<const uint8_t *>(st),
                           "ST_BIBLE_BOOKS", 1) >= 0;
      Free(st);
    }
    break;
  }
  default:
    Free(filename);
    return EdCpp(link_st, EDF_BAIL);
  }
  Free(filename);
  return res;
}

extern "C" bool DocLinkChkCpp(CDoc *doc, const char *link_st)
{
  if (!doc || !link_st)
    return false;
  auto *st = FileNameAbs(doc->filename.name, *CurrentTask());
  auto *dirc = st ? DirContextNewCpp(st, false, false, false) : nullptr;
  Free(st);
  if (!dirc)
    return false;
  uint64_t res;
  const bool okay = CallHolyC1ResultChecked(
      reinterpret_cast<uintptr_t>(DocLinkChkTypeHC),
      reinterpret_cast<uintptr_t>(link_st), &res);
  DirContextDelCpp(dirc, true);
  if (!okay)
    RethrowHolyC();
  return res;
}

extern "C" char *DocLinkFileCpp(const char *link_st, CTask *mem_task)
{
  if (!link_st)
    return nullptr;
  char *filename = nullptr, *res = nullptr;
  auto &task = *CurrentTask();
  switch (EdLinkCvtCpp(link_st, &filename, nullptr, nullptr, 0)) {
  case LK_FILE:
  case LK_FILE_ANCHOR:
  case LK_FILE_FIND:
  case LK_FILE_LINE:
  case LK_PLAIN:
  case LK_PLAIN_FIND:
  case LK_PLAIN_LINE:
    if (auto *st =
            FileNameAbs(filename, task, FUF_Z_OR_NOT_Z | FUF_SCAN_PARENTS)) {
      res = StrNew(st, task.data_heap);
      Free(st);
    }
    break;
  case LK_BIBLE_FIND:
    res = StrNew(BIBLE_FILENAME, MemTaskHeap(mem_task));
    break;
  }
  Free(filename);
  return res;
}
