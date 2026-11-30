#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

static int64_t DEPtrCompare(const void *e1, const void *e2)
{
  const auto *a = *static_cast<CDocEntryBase *const *>(e1);
  const auto *b = *static_cast<CDocEntryBase *const *>(e2);
  return StrCmpCpp(reinterpret_cast<const uint8_t *>(a->tag),
                   reinterpret_cast<const uint8_t *>(b->tag));
}

extern "C" int64_t SortCpp(const char *_in_name, const char *_out_name,
                           int64_t entry_lines, uint8_t unique)
{
  if (!_in_name || entry_lines <= 0)
    return 0;
  auto *in_name = ExtDftCpp(_in_name, "DD.Z");
  if (!in_name)
    return 0;
  auto *out_name = _out_name ? ExtDftCpp(_out_name, "DD.Z")
                             : StrNew(in_name, CurrentTask()->data_heap);
  auto *doc = out_name
                  ? DocReadCpp(in_name, DOCF_PLAIN_TEXT_TABS | DOCF_NO_CURSOR)
                  : nullptr;
  Free(in_name);
  if (!doc || StrLen(out_name) >= sizeof(doc->filename.name)) {
    DocDelCpp(doc);
    Free(out_name);
    return 0;
  }

  int64_t cnt = 0;
  for (auto *doc_e = doc->head.next; doc_e != &doc->head; doc_e = doc_e->next)
    if (doc_e->Type() == DOCT_TEXT)
      cnt++;
  auto **a = reinterpret_cast<CDocEntryBase **>(
      MAlloc(cnt * sizeof(CDocEntryBase *), CurrentTask()->data_heap));
  if (!a && cnt) {
    DocDelCpp(doc);
    Free(out_name);
    return 0;
  }

  int64_t i = 0;
  for (auto *doc_e = doc->head.next; doc_e != &doc->head;) {
    auto *doc_e1 = doc_e->next;
    if (doc_e->Type() == DOCT_TEXT) {
      doc_e->last->next = doc_e->next;
      doc_e->next->last = doc_e->last;
      a[i++] = doc_e;
    } else
      DocEntryDel(*doc, *doc_e);
    doc_e = doc_e1;
  }

  if (entry_lines <= cnt)
    QSortNative(a, cnt / entry_lines, entry_lines * sizeof(*a), &DEPtrCompare);
  int64_t res = 0;
  CDocEntryBase *last = nullptr;
  for (i = 0; i < cnt;) {
    const bool keep = !unique || !last || DEPtrCompare(&a[i], &last);
    if (keep) {
      last = a[i];
      res++;
    }
    for (int64_t j = 0; j < entry_lines && i < cnt; j++, i++) {
      DocEntryInsert(*a[i], doc->head);
      if (keep) {
        doc->cur_entry = &doc->head;
        doc->cur_col = 0;
        DocPutS(*doc, "\n", 1);
      } else
        DocEntryDel(*doc, *a[i]);
    }
  }
  StrCpyCpp(doc->filename.name, out_name);
  DocWriteCpp(doc, false);
  Free(a);
  DocDelCpp(doc);
  Free(out_name);
  return res;
}

static bool DocWordChar(const uint32_t *char_bmp, uint8_t ch)
{
  return (char_bmp[ch >> 5] >> (ch & 31)) & 1;
}

static int64_t DocWordsFile(CDoc &doc_out, const char *filename,
                            const uint32_t *char_bmp)
{
  auto *doc_in = DocReadCpp(filename, 0);
  if (!doc_in)
    return 0;
  int64_t res = 0;
  for (auto *doc_e = doc_in->head.next; doc_e != &doc_in->head;
       doc_e = doc_e->next)
    if ((doc_e->de_flags & DOCEF_TAG) && doc_e->tag) {
      auto *ptr = doc_e->tag;
      while (*ptr) {
        while (*ptr && !DocWordChar(char_bmp, *ptr))
          ptr++;
        auto *ptr2 = ptr;
        while (*ptr && DocWordChar(char_bmp, *ptr))
          ptr++;
        auto ch = *ptr;
        *ptr = 0;
        if (*ptr2) {
          const auto arg = reinterpret_cast<uintptr_t>(ptr2);
          DocPrintCpp(&doc_out, "%s\n", 1, &arg);
          res++;
        }
        *ptr = ch;
      }
    }
  DocDelCpp(doc_in);
  return res;
}

extern "C" int64_t WordsCpp(const char *files_find_mask,
                            const uint32_t *char_bmp, const char *fu_flags)
{
  auto *doc_out = DocNewCpp(nullptr, nullptr);
  if (!doc_out)
    return 0;
  const auto fuf_flags = FileUtilityFlags("+r+f+F+T", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  int64_t res = 0;
  if (!char_bmp)
    char_bmp = char_bmp_alpha;
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    res += DocWordsFile(*doc_out, tmpde->full_name, char_bmp);
  DirTreeDelCpp(tmpde1);
  DocInsDocCpp(nullptr, doc_out);
  DocDelCpp(doc_out);
  return res;
}

static int64_t LongLinesFile(const char *filename, int64_t cols)
{
  auto *doc = DocReadCpp(filename, 0);
  if (!doc)
    return 0;
  int64_t res = 0;
  for (auto *doc_e = doc->head.next; doc_e != &doc->head; doc_e = doc_e->next)
    if (doc_e->Type() == DOCT_NEW_LINE && doc_e->x > cols)
      res++;
  DocDelCpp(doc);
  if (res) {
    const uint64_t arg = res;
    PrintCpp("%04d ", 1, &arg);
    PutFileLinkCpp(filename, nullptr, 0, false);
    PrintCpp("\n", 0, nullptr);
  }
  return res;
}

extern "C" int64_t LongLinesCpp(const char *files_find_mask, int64_t cols,
                                const char *fu_flags)
{
  const auto fuf_flags = FileUtilityFlags("+r+f+F+S", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  int64_t res = 0;
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    if (LongLinesFile(tmpde->full_name, cols))
      res++;
  DirTreeDelCpp(tmpde1);
  return res;
}

static void SUFile(const char *filename, int64_t suf_flags,
                   uint64_t indent_scale_factor)
{
  auto *doc = DocReadCpp(filename, DOCF_PLAIN_TEXT_TABS | DOCF_NO_CURSOR);
  if (!doc)
    return;
  bool chged = false;
  int64_t reduced = 0;
  for (auto *doc_e = doc->head.next; doc_e != &doc->head; doc_e = doc_e->next)
    if (doc_e->Type() == DOCT_TEXT && doc_e->tag) {
      auto *dst = MStrUtilCpp(doc_e->tag, suf_flags, indent_scale_factor);
      if (StrCmpCpp(reinterpret_cast<uint8_t *>(dst),
                    reinterpret_cast<uint8_t *>(doc_e->tag))) {
        reduced += int64_t(StrLen(doc_e->tag)) - int64_t(StrLen(dst));
        chged = true;
        Free(doc_e->tag);
        doc_e->tag = dst;
      } else
        Free(dst);
    }
  if (chged) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(filename),
                          uint64_t(reduced)};
    PrintCpp("Reduced %s by %d chars\n", 2, args);
    DocWriteCpp(doc, false);
  }
  DocDelCpp(doc);
}

extern "C" void SUCpp(const char *files_find_mask, int64_t suf_flags,
                      const char *fu_flags, uint64_t indent_scale_factor)
{
  const auto fuf_flags = FileUtilityFlags("+f+F+T", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next)
    SUFile(tmpde->full_name, suf_flags, indent_scale_factor);
  DirTreeDelCpp(tmpde1);
}

extern "C" void S2TCpp(const char *files_find_mask, const char *fu_flags)
{
  SUCpp(files_find_mask, SUF_S2T | SUF_REM_TRAILING, fu_flags, 0);
}
