#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void FindHC();

constexpr uint64_t FUF_IGNORE = 1 << 2, FUF_ALL = 1 << 3, FUF_CANCEL = 1 << 4,
                   FUF_REPLACE = 1 << 5;
constexpr uint64_t FUF_WHOLE_LABELS = 1 << 22,
                   FUF_WHOLE_LABELS_BEFORE = 1 << 23,
                   FUF_WHOLE_LABELS_AFTER = 1 << 24;
constexpr uint64_t FIND_FLAGS = FUF_IGNORE | FUF_ALL | FUF_WHOLE_LABELS |
                                FUF_WHOLE_LABELS_BEFORE |
                                FUF_WHOLE_LABELS_AFTER;

constexpr int64_t FND_REPLACE = 0, FND_ALL = 2, FND_ED = 3, FND_ABORT_FILE = 4,
                  FND_SKIP_FILE = 5;

static int64_t PopUpFindMenu()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  constexpr char buttons[] = "$CM+LX,2,4$$BT,\"REPLACE\",LE=0$"
                             "$CM+LX,22,0$$BT,\"SKIP\",LE=1$"
                             "$CM+LX,2,4$$BT,\"ALL\",LE=2$"
                             "$CM+LX,22,0$$BT,\"ABORT ALL\",LE=DOCM_CANCEL$"
                             "$CM+LX,2,4$$BT,\"EDIT\",LE=3$"
                             "$CM+LX,22,0$$BT,\"ABORT FILE\",LE=4$"
                             "$CM+LX,2,4$$BT,\"SKIP FILE\",LE=5$\n";
  DocPutS(*doc, buttons, sizeof(buttons) - 1);
  const auto i = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return i;
}

static void FindPrint(const char *fmt, int64_t argc, const uint64_t *argv)
{
  auto *doc = DocPut();
  const auto old_flags = doc ? doc->flags & DOCF_PLAIN_TEXT : 0;
  if (doc)
    doc->flags |= DOCF_PLAIN_TEXT;
  PrintCpp(fmt, argc, argv);
  if (doc)
    doc->flags = (doc->flags & ~DOCF_PLAIN_TEXT) | old_flags;
}

static void FindWrite(CDoc *doc)
{
  DocWriteCpp(doc, false);
  const uint64_t args[]{reinterpret_cast<uintptr_t>(doc->filename.name)};
  PrintCpp("Wrote:%s\n", 1, args);
}

static int64_t FindFile(const char *needle_str, const char *haystack_filename,
                        uint64_t &fuf_flags, const char *replace_text)
{
  auto *doc =
      DocReadCpp(haystack_filename, DOCF_PLAIN_TEXT_TABS | DOCF_NO_CURSOR);
  if (!doc)
    return 0;
  int64_t ss_flags = fuf_flags & FUF_IGNORE ? SFF_IGNORE_CASE : 0;
  if (fuf_flags & FUF_WHOLE_LABELS)
    ss_flags |= SFG_WHOLE_LABELS;
  if (fuf_flags & FUF_WHOLE_LABELS_BEFORE)
    ss_flags |= SFF_WHOLE_LABELS_BEFORE;
  if (fuf_flags & FUF_WHOLE_LABELS_AFTER)
    ss_flags |= SFF_WHOLE_LABELS_AFTER;

  const auto plen = StrLen(needle_str),
             rlen = replace_text ? StrLen(replace_text) : 0;
  int64_t cnt = 0;
  bool write_this_file = false, cont = true;
  auto *doc_e = doc->head.next;
  while (doc_e != &doc->head && cont) {
    if (doc_e->Type() == DOCT_TEXT) {
      const char *src = doc_e->tag;
      bool first_on_line = true;
      while (src && cont && (src = StrFindCpp(needle_str, src, ss_flags))) {
        cnt++;
        if (first_on_line || (fuf_flags & FUF_REPLACE)) {
          first_on_line = false;
          if (!IsSilentCpp()) {
            PutFileLinkCpp(haystack_filename, nullptr, doc_e->y + 1, true);
            const uint64_t args[]{reinterpret_cast<uintptr_t>(doc_e->tag)};
            FindPrint(" %s\n", 1, args);
          }
        }
        if (!(fuf_flags & FUF_REPLACE)) {
          src++;
          continue;
        }

        const auto i = fuf_flags & FUF_ALL ? FND_ALL : PopUpFindMenu();
        if (i == FND_ALL)
          fuf_flags |= FUF_ALL;
        else if (i < 0 || i == FND_ABORT_FILE) {
          if (i < 0)
            fuf_flags |= FUF_CANCEL;
          cont = false;
          write_this_file = false;
        } else if (i == FND_SKIP_FILE)
          cont = false;

        if (i == FND_REPLACE || i == FND_ALL) {
          const auto dlen = StrLen(doc_e->tag);
          const auto col = static_cast<size_t>(src - doc_e->tag);
          auto *dst = reinterpret_cast<char *>(
              MAlloc(dlen - plen + rlen + 1, MemTaskHeap(doc->mem_task)));
          if (!dst) {
            write_this_file = false;
            cont = false;
            break;
          }
          MemCpy(dst, doc_e->tag, col);
          MemCpy(dst + col, replace_text, rlen);
          src = dst + col + rlen;
          MemCpy(dst + col + rlen, doc_e->tag + col + plen,
                 dlen - col - plen + 1);
          Free(doc_e->tag);
          doc_e->tag = dst;
          const uint64_t args[]{reinterpret_cast<uintptr_t>(haystack_filename),
                                uint64_t(doc_e->y + 1),
                                reinterpret_cast<uintptr_t>(dst)};
          FindPrint("%12s,%04d*%s\n", 3, args);
          write_this_file = true;
        } else if (i == FND_ED) {
          auto *name_buf = StrNew(doc->filename.name, CurrentTask()->data_heap);
          if (!name_buf) {
            cont = false;
            break;
          }
          doc->flags &= ~DOCF_NO_CURSOR;
          doc->cur_entry = doc_e;
          doc->cur_col = doc_e->min_col;
          FindWrite(doc);
          DocDelCpp(doc);
          EdCpp(name_buf, 0);
          doc = DocReadCpp(name_buf, DOCF_PLAIN_TEXT_TABS);
          Free(name_buf);
          if (!doc)
            return cnt;
          doc_e = doc->cur_entry;
          if (doc_e->last != &doc->head)
            doc_e = doc_e->last;
          src = nullptr;
          write_this_file = false;
        } else
          src++;
      }
    }
    doc_e = doc_e->next;
  }
  if (write_this_file)
    FindWrite(doc);
  DocDelCpp(doc);
  return cnt;
}

extern "C" int64_t FindCpp(const char *needle_str, const char *files_find_mask,
                           const char *fu_flags, const char *replace_text)
{
  auto fuf_flags = FileUtilityFlags("+r+i+f+F+T", fu_flags);
  if (fuf_flags & ~(FUG_FILES_FIND | FIND_FLAGS))
    RaiseHolyC(0x465546); // FUF
  if (!needle_str || !*needle_str)
    return 0;
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags & FUG_FILES_FIND);
  fuf_flags &= FIND_FLAGS;
  if (replace_text)
    fuf_flags |= FUF_REPLACE;
  int64_t cnt = 0;
  for (auto *tmpde = tmpde1; tmpde && !(fuf_flags & FUF_CANCEL);
       tmpde = tmpde->next)
    cnt += FindFile(needle_str, tmpde->full_name, fuf_flags, replace_text);
  DirTreeDelCpp(tmpde1);
  return cnt;
}

extern "C" int64_t FileOccCpp(const char *needle_str,
                              const char *files_find_mask, const char *fu_flags)
{
  const auto old_silent = SilentCpp(true);
  uint64_t cnt;
  const bool okay =
      CallHolyC4Checked(reinterpret_cast<uintptr_t>(FindHC),
                        reinterpret_cast<uintptr_t>(needle_str),
                        reinterpret_cast<uintptr_t>(files_find_mask),
                        reinterpret_cast<uintptr_t>(fu_flags), 0, &cnt);
  SilentCpp(old_silent);
  if (!okay)
    RethrowHolyC();
  return cnt;
}
