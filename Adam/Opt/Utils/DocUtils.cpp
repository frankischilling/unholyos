#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

constexpr uint64_t FUF_CANCEL = 1 << 4, FUF_RISKY = 1 << 5;

// CursorRem and Collapse keep the directory entry's original timestamp.
static void DocWriteDate(CDoc *doc, CDate datetime)
{
  const auto *name = doc->filename.name;
  if (name[0] == 'A' && name[2] == ':')
    return;
  size_t size;
  if (auto *data = DocSaveCpp(doc, &size)) {
    FileWriteCpp(name, data, size, DateBits(datetime), doc->file_attr);
    Free(data);
  }
}

static void CursorRemFile(const CDirEntry &de)
{
  if (auto *doc = DocReadCpp(de.full_name, DOCF_PLAIN_TEXT | DOCF_NO_CURSOR)) {
    DocWriteDate(doc, de.datetime);
    DocDelCpp(doc);
  }
}

extern "C" void CursorRemCpp(const char *files_find_mask)
{
  const auto fuf_flags = FileUtilityFlags("+r+T+f+F+O", nullptr);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    CursorRemFile(*tmpde);
  DirTreeDelCpp(tmpde1);
}

static void CollapseFile(const CDirEntry &de, bool collapse)
{
  if (auto *doc = DocReadCpp(de.full_name, DOCF_NO_CURSOR)) {
    DocCollapseCpp(collapse, doc);
    DocWriteDate(doc, de.datetime);
    DocDelCpp(doc);
  }
}

extern "C" void CollapseCpp(const char *files_find_mask, uint8_t collapse,
                            const char *fu_flags)
{
  const auto fuf_flags = FileUtilityFlags("+r+f+F+$+O", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  for (auto *tmpde = tmpde1; tmpde && !(fuf_flags & FUF_CANCEL);
       tmpde = tmpde->next)
    CollapseFile(*tmpde, collapse);
  DirTreeDelCpp(tmpde1);
}

static int64_t DocOptEntry(CDocEntryBase &base, uint64_t fuf_flags)
{
  auto &flags = base.de_flags;
  if (!(flags & DOCEF_LINK) || !(flags & (DOCEF_AUX_STR | DOCEF_TAG)))
    return 0;

  auto &doc_e = reinterpret_cast<CDocEntry &>(base);
  int64_t res = 0;
  if ((flags & DOCEF_AUX_STR) && (flags & DOCEF_TAG) && doc_e.aux_str &&
      base.tag && !StrNCmpCpp(doc_e.aux_str, "FI:", 3) &&
      !StrCmpCpp(reinterpret_cast<const uint8_t *>(doc_e.aux_str + 3),
                 reinterpret_cast<const uint8_t *>(base.tag))) {
    Free(doc_e.aux_str);
    doc_e.aux_str = nullptr;
    flags &= ~DOCEF_AUX_STR;
    res++;
  }

  auto *dst = flags & DOCEF_AUX_STR ? doc_e.aux_str : base.tag;
  if (dst && StrMatchCpp(".Z", dst))
    if (auto *st = DocLinkFileCpp(dst, nullptr)) {
      if (FileFindCpp(st, nullptr, 0)) {
        if (IsDotZCpp(st))
          st[StrLen(st) - 2] = 0;
        auto i = StrLen(st);
        if (auto *st2 = const_cast<char *>(StrMatchCpp(st, dst));
            st2 && st2[i] == '.' && st2[i + 1] == 'Z') {
          StrCpyCpp(st2 + i, st2 + i + 2);
          res++;
        }
      }
      Free(st);
    }
  if (fuf_flags & FUF_RISKY) {
    if ((flags & DOCEF_AUX_STR) && doc_e.aux_str)
      if (auto *st = const_cast<char *>(StrMatchCpp(".Z", doc_e.aux_str))) {
        StrCpyCpp(st, st + 2);
        res++;
      }
    if ((flags & DOCEF_TAG) && base.tag)
      if (auto *st = const_cast<char *>(StrMatchCpp(".Z", base.tag))) {
        StrCpyCpp(st, st + 2);
        res++;
      }
  }
  return res;
}

static int64_t DocOptDoc(CDoc &doc, uint64_t fuf_flags)
{
  constexpr uint64_t duplicate_types =
      uint64_t{1} << DOCT_LEFT_MARGIN | uint64_t{1} << DOCT_RIGHT_MARGIN |
      uint64_t{1} << DOCT_HEADER | uint64_t{1} << DOCT_FOOTER |
      uint64_t{1} << DOCT_FOREGROUND | uint64_t{1} << DOCT_BACKGROUND |
      uint64_t{1} << DOCT_DFT_FOREGROUND | uint64_t{1} << DOCT_DFT_BACKGROUND |
      uint64_t{1} << DOCT_WORD_WRAP | uint64_t{1} << DOCT_HIGHLIGHT |
      uint64_t{1} << DOCT_BLINK | uint64_t{1} << DOCT_INVERT |
      uint64_t{1} << DOCT_UNDERLINE | uint64_t{1} << DOCT_SHIFTED_X |
      uint64_t{1} << DOCT_SHIFTED_Y;
  CDocLock lock(doc);
  DocRecalc(doc);
  CDocEntryBase *doc_e_last = nullptr;
  int64_t res = 0;
  for (auto *doc_e = doc.head.next; doc_e != &doc.head;) {
    auto *doc_e1 = doc_e->next;
    if ((res += DocOptEntry(*doc_e, fuf_flags)))
      res += DocOptEntry(*doc_e, fuf_flags);
    const auto type = doc_e->Type();
    if (doc_e_last && (doc_e_last->type & ~0xFF00) == (doc_e->type & ~0xFF00) &&
        doc_e_last->de_flags == doc_e->de_flags && type < 64 &&
        ((duplicate_types >> type) & 1) &&
        reinterpret_cast<CDocEntry *>(doc_e_last)->attr ==
            reinterpret_cast<CDocEntry *>(doc_e)->attr) {
      DocEntryDel(doc, *doc_e);
      res++;
    } else
      doc_e_last = doc_e;
    doc_e = doc_e1;
  }
  DocRecalc(doc);
  return res;
}

static int64_t DocOptFile(const char *filename, uint64_t fuf_flags)
{
  auto *doc = DocReadCpp(filename, 0);
  if (!doc)
    return 0;
  const auto res = DocOptDoc(*doc, fuf_flags);
  if (res) {
    const uint64_t args[]{uint64_t(res),
                          reinterpret_cast<uintptr_t>(doc->filename.name)};
    PrintCpp("-%d:%s\n", 2, args);
    DocWriteCpp(doc, false);
  }
  DocDelCpp(doc);
  return res;
}

static int64_t DocOptLst(CDirEntry *tmpde, uint64_t fuf_flags)
{
  int64_t res = 0;
  while (tmpde) {
    auto *tmpde1 = tmpde->next;
    if (tmpde->attr & RS_ATTR_DIR) {
      if (tmpde->sub) {
        const uint64_t args[]{reinterpret_cast<uintptr_t>(tmpde->full_name)};
        PrintCpp("Scanning Directory: %s\n", 1, args);
        res += DocOptLst(tmpde->sub, fuf_flags);
      }
    } else
      res += DocOptFile(tmpde->full_name, fuf_flags);
    DirEntryDelCpp(tmpde);
    tmpde = tmpde1;
  }
  return res;
}

extern "C" int64_t DocOptCpp(const char *files_find_mask, const char *fu_flags)
{
  const auto fuf_flags = FileUtilityFlags("+r+$", fu_flags);
  return DocOptLst(FilesFindCpp(files_find_mask, fuf_flags & FUG_FILES_FIND),
                   fuf_flags & ~FUG_FILES_FIND);
}
