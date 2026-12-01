#include "Diff.hpp"
#include "../../../Kernel/Compress.hpp"
#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void _MEMCMP();
extern "C" CArcCompress *CompressBufCpp(const uint8_t *src, int64_t size,
                                        void *mem_task);

enum
{
  DS_USE_FILE1,
  DS_USE_FILE2,
  DS_REMAINDER_1,
  DS_REMAINDER_2,
  DS_ABORT_FILE
};

static int64_t PopUpDiffMenu()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  constexpr char buttons[] =
      "$CM+LX,2,4$$FG$$BT,\"USE FILE1\",LE=0$"
      "$CM+LX,24,0$$CYAN$$BT,\"USE FILE2\",LE=1$"
      "$CM+LX,2,4$$FG$$BT,\"REMAINDER ALL FILE1\",LE=2$"
      "$CM+LX,24,0$$CYAN$$BT,\"REMAINDER ALL FILE2\",LE=3$"
      "$CM+LX,2,4$$FG$$BT,\"ABORT FILE\",LE=4$"
      "$CM+LX,24,0$$FG$$BT,\"ABORT ALL FILES\",LE=DOCM_CANCEL$\n";
  DocPutS(*doc, buttons, sizeof(buttons) - 1);
  auto res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

static int64_t DiffEntriesCompare(const CDocEntryBase *e1,
                                  const CDocEntryBase *e2)
{
  return StrCmpCpp(reinterpret_cast<const uint8_t *>(e1->tag),
                   reinterpret_cast<const uint8_t *>(e2->tag));
}

struct CDiffLines
{
  int64_t cnt;
  CDocEntryBase **sorted, **unsorted;
};

static void DiffLineNum(const CDiffLines &lines, int64_t lo, int64_t hi,
                        const char *fmt, const char *unknown)
{
  auto i = lo < lines.cnt ? lo : hi - 1;
  if (i >= 0 && i < lines.cnt) {
    const uint64_t line = uint64_t(lines.unsorted[i]->y) + 1;
    PrintCpp(fmt, 1, &line);
  } else
    PrintCpp(unknown, 0, nullptr);
}

static void DiffPrint(const CDiffLines &lines, int64_t lo, int64_t hi)
{
  for (auto i = lo > 0 ? lo - 1 : 0; i < hi; i++) {
    auto *cur_l = DocPut();
    const auto old_flags = cur_l ? cur_l->flags & DOCF_PLAIN_TEXT : 0;
    if (cur_l)
      cur_l->flags |= DOCF_PLAIN_TEXT;
    const uint64_t arg = reinterpret_cast<uintptr_t>(lines.unsorted[i]->tag);
    PrintCpp("%s", 1, &arg);
    if (cur_l)
      cur_l->flags = (cur_l->flags & ~DOCF_PLAIN_TEXT) | old_flags;
    PrintCpp("\n", 0, nullptr);
  }
}

static void DiffSel(CDoc &doc, CDocEntryBase &discarded, int64_t &df_flags,
                    int64_t j1_lo, int64_t j1_hi, int64_t j2_lo, int64_t j2_hi,
                    const CDiffLines &a, const CDiffLines &b)
{
  if (df_flags & (DF_ABORT_FILE | DF_ABORT_ALL_FILES))
    return;
  PrintCpp("$RED$", 0, nullptr);
  DiffLineNum(a, j1_lo, j1_hi, "%d,", "***,");
  DiffLineNum(b, j2_lo, j2_hi, "%d", "***");
  PrintCpp("---------------------$FG$\n", 0, nullptr);
  DiffPrint(a, j1_lo, j1_hi);
  PrintCpp("$CYAN$", 0, nullptr);
  DiffPrint(b, j2_lo, j2_hi);
  PrintCpp("$FG$", 0, nullptr);

  bool use_file1 = true;
  if (!(df_flags & DF_NO_MORE_PMTS_THIS_FILE))
    switch (PopUpDiffMenu()) {
    case DS_USE_FILE1:
      break;
    case DS_USE_FILE2:
      use_file1 = false;
      break;
    case DS_REMAINDER_1:
      df_flags = (df_flags & ~DF_REMAINDER_ALL_FILE2) | DF_REMAINDER_ALL_FILE1 |
                 DF_NO_MORE_PMTS_THIS_FILE;
      break;
    case DS_REMAINDER_2:
      df_flags = (df_flags & ~DF_REMAINDER_ALL_FILE1) | DF_REMAINDER_ALL_FILE2 |
                 DF_NO_MORE_PMTS_THIS_FILE;
      break;
    case DS_ABORT_FILE:
      df_flags |= DF_DONT_MODIFIED | DF_ABORT_FILE | DF_NO_MORE_PMTS_THIS_FILE;
      break;
    default:
      df_flags |=
          DF_DONT_MODIFIED | DF_ABORT_ALL_FILES | DF_NO_MORE_PMTS_THIS_FILE;
      break;
    }
  if ((df_flags & DF_REMAINDER_ALL_FILE2) &&
      !(df_flags & (DF_DONT_MODIFIED | DF_REMAINDER_ALL_FILE1)))
    use_file1 = false;
  if (use_file1)
    return;

  CDocEntryBase staged{};
  staged.next = staged.last = &staged;
  const auto bin_num = doc.cur_bin_num;
  for (auto *e = b.unsorted[j2_lo]; e != b.unsorted[j2_hi]; e = e->next) {
    auto *copy = DocEntryCopy(doc, *e);
    if (!copy) {
      while (staged.next != &staged)
        DocEntryDel(doc, *staged.next);
      doc.cur_bin_num = bin_num;
      df_flags |= DF_DONT_MODIFIED | DF_ABORT_FILE | DF_NO_MORE_PMTS_THIS_FILE;
      return;
    }
    DocEntryInsert(*copy, staged);
  }
  auto *before = a.unsorted[j1_hi];
  auto *entry = a.unsorted[j1_lo];
  while (entry != before) {
    auto *next = entry->next;
    if (doc.cur_entry == entry)
      doc.cur_entry = next;
    entry->last->next = next;
    next->last = entry->last;
    // The sorted line array still references these entries in later hunks.
    DocEntryInsert(*entry, discarded);
    entry = next;
  }
  for (auto *copy = staged.next; copy != &staged;) {
    auto *next = copy->next;
    DocEntryInsert(*copy, *before);
    copy = next;
  }
  df_flags |= DF_MODIFIED;
}

static bool DiffSub(CDoc &doc, CDocEntryBase &discarded, int64_t &df_flags,
                    int64_t j1_lo, int64_t j1_hi, int64_t j2_lo, int64_t j2_hi,
                    const CDiffLines &a, const CDiffLines &b)
{
  if (j1_lo >= j1_hi || j2_lo >= j2_hi) {
    if (j1_lo >= j1_hi && j2_lo >= j2_hi)
      return false;
    DiffSel(doc, discarded, df_flags, j1_lo, j1_hi, j2_lo, j2_hi, a, b);
    return true;
  }

  int64_t best_j1 = 0, best_j2 = 0, best_score = 0;
  // Match the longest contiguous run among equal tags in the two intervals.
  for (int64_t i1 = 0, i2 = 0; i1 < a.cnt && i2 < b.cnt;) {
    auto j1 = a.sorted[i1]->user_data;
    auto j2 = b.sorted[i2]->user_data;
    if (j1 < j1_lo || j1 >= j1_hi)
      i1++;
    else if (j2 < j2_lo || j2 >= j2_hi)
      i2++;
    else {
      auto i = DiffEntriesCompare(a.sorted[i1], b.sorted[i2]);
      if (i > 0)
        i2++;
      else if (i < 0)
        i1++;
      else {
        for (auto i2b = i2;
             i2b < b.cnt && !DiffEntriesCompare(a.sorted[i1], b.sorted[i2b]);
             i2b++) {
          j2 = b.sorted[i2b]->user_data;
          if (j2 < j2_lo || j2 >= j2_hi)
            continue;
          const auto n = j1_hi - j1 < j2_hi - j2 ? j1_hi - j1 : j2_hi - j2;
          int64_t score = 0;
          while (score < n && !DiffEntriesCompare(a.unsorted[j1 + score],
                                                  b.unsorted[j2 + score]))
            score++;
          if (score > best_score) {
            best_score = score;
            best_j1 = j1;
            best_j2 = j2;
          }
        }
        i1++;
      }
    }
  }
  if (!best_score) {
    DiffSel(doc, discarded, df_flags, j1_lo, j1_hi, j2_lo, j2_hi, a, b);
    return true;
  }
  auto left =
      DiffSub(doc, discarded, df_flags, j1_lo, best_j1, j2_lo, best_j2, a, b);
  auto right = DiffSub(doc, discarded, df_flags, best_j1 + best_score, j1_hi,
                       best_j2 + best_score, j2_hi, a, b);
  return left || right;
}

static bool DiffBins(const CDoc &doc1, const CDoc &doc2)
{
  const auto &a = doc1.bin_head;
  const auto &b = doc2.bin_head;
  if (a.last->num != b.last->num)
    return true;
  auto *tmpb1 = a.next, *tmpb2 = b.next;
  while (tmpb1 != &a && tmpb2 != &b) {
    if (tmpb1->size != tmpb2->size ||
        CallHolyC3(reinterpret_cast<uintptr_t>(_MEMCMP),
                   reinterpret_cast<uintptr_t>(tmpb1->data),
                   reinterpret_cast<uintptr_t>(tmpb2->data), tmpb1->size))
      return true;
    tmpb1 = tmpb1->next;
    tmpb2 = tmpb2->next;
  }
  return tmpb1 != &a || tmpb2 != &b;
}

static bool DiffLines(CDoc &doc, CDiffLines &lines)
{
  for (auto *e = doc.head.next; e != &doc.head; e = e->next)
    if (e->Type() == DOCT_TEXT)
      e->user_data = lines.cnt++;
  lines.sorted = reinterpret_cast<CDocEntryBase **>(MAlloc(
      (2 * lines.cnt + 1) * sizeof(*lines.sorted), CurrentTask()->data_heap));
  if (!lines.sorted)
    return false;
  lines.unsorted = lines.sorted + lines.cnt;
  for (auto *e = doc.head.next; e != &doc.head; e = e->next)
    if (e->Type() == DOCT_TEXT)
      lines.sorted[e->user_data] = lines.unsorted[e->user_data] = e;
  lines.unsorted[lines.cnt] = &doc.head;
  QSortNative(lines.sorted, lines.cnt, sizeof(*lines.sorted),
              [](const void *e1, const void *e2) {
                return DiffEntriesCompare(
                    *static_cast<CDocEntryBase *const *>(e1),
                    *static_cast<CDocEntryBase *const *>(e2));
              });
  return true;
}

extern "C" uint64_t DiffCpp(const char *dst_file, const char *src_file,
                            int64_t *_df_flags)
{
  auto df_flags = _df_flags ? *_df_flags & DF_ABORT_ALL_FILES : 0;
  auto *doc1 = DocReadCpp(dst_file, DOCF_PLAIN_TEXT_TABS | DOCF_NO_CURSOR);
  auto *doc2 = DocReadCpp(src_file, DOCF_PLAIN_TEXT_TABS | DOCF_NO_CURSOR);
  CDiffLines a{}, b{};
  bool res = false;
  if (doc1 && doc2 && DiffLines(*doc1, a) && DiffLines(*doc2, b)) {
    CDocEntryBase discarded{};
    discarded.next = discarded.last = &discarded;
    res = DiffSub(*doc1, discarded, df_flags, 0, a.cnt, 0, b.cnt, a, b);
    while (discarded.next != &discarded)
      DocEntryDel(*doc1, *discarded.next);
    if ((df_flags & DF_MODIFIED) && !(df_flags & DF_DONT_MODIFIED))
      DocWriteCpp(doc1, false);
    if (DiffBins(*doc1, *doc2)) {
      PrintCpp("$RED$Bin Data is Different$FG$\n", 0, nullptr);
      res = true;
    }
  }
  DocDelCpp(doc1);
  DocDelCpp(doc2);
  Free(a.sorted);
  Free(b.sorted);
  if (_df_flags)
    *_df_flags = df_flags;
  return res;
}

static int64_t ZRepCompare(const void *a, const void *b)
{
  const auto *e1 = *static_cast<CDirEntry *const *>(a);
  const auto *e2 = *static_cast<CDirEntry *const *>(b);
  const uint64_t v1 = e1->user_data, v2 = e2->user_data;
  if (v1 == v2)
    return 0;
  constexpr uint64_t infinity = 0x7FF0000000000000;
  if (v1 == infinity || v2 == infinity)
    return v2 == infinity ? 1 : -1;
  const auto i = F64ToI64(F64SubBits(v2, v1), 0x0C00);
  return (i > 0) - (i < 0);
}

extern "C" void ZipRepCpp(const char *files_find_mask, const char *fu_flags,
                          uint8_t just_text_not_graphics)
{
  const auto flags = FileUtilityFlags("+r+F+S", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, flags);
  auto **sort_buf = reinterpret_cast<CDirEntry **>(MAlloc(
      LinkedLstCntCpp(tmpde1) * sizeof(CDirEntry *), CurrentTask()->data_heap));
  if (sort_buf) {
    int64_t cnt = 0;
    for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next) {
      if (tmpde->attr & RS_ATTR_DIR)
        continue;
      size_t size;
      auto *buf = FileReadCpp(tmpde->full_name, &size, nullptr);
      if (!buf)
        continue;
      if (just_text_not_graphics)
        size = StrLen(reinterpret_cast<const char *>(buf));
      auto *arc = CompressBufCpp(buf, size, nullptr);
      Free(buf);
      if (arc) {
        tmpde->user_data = F64DivBits(
            F64MulBits(F64FromI64(100), F64FromI64(arc->compressed_size)),
            F64FromI64(arc->expanded_size));
        sort_buf[cnt++] = tmpde;
        Free(arc);
      }
    }
    QSortNative(sort_buf, cnt, sizeof(*sort_buf), &ZRepCompare);
    for (int64_t i = 0; i < cnt; i++) {
      const uint64_t args[]{uint64_t(sort_buf[i]->user_data),
                            uint64_t(sort_buf[i]->size)};
      PrintCpp("%4.1f%% %04X ", 2, args);
      PutFileLinkCpp(sort_buf[i]->full_name, nullptr, 0, false);
      PrintCpp("\n", 0, nullptr);
    }
  }
  Free(sort_buf);
  DirTreeDelCpp(tmpde1);
}
