#include "../../ABlkDev/ADskB.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" uint64_t ScanKeyCpp(int64_t *ch, int64_t *scan_code, uint8_t echo);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void DocLinkChkHC();

constexpr uint64_t FUF_CANCEL = 0x10;

static int64_t LinkChkDoc(CDoc &doc, uint64_t &fuf_flags, bool &okay)
{
  CDocLock lock(doc);
  auto *task = CurrentTask();
  int64_t res = 0;
  for (auto *doc_e = doc.head.next; doc_e != &doc.head; doc_e = doc_e->next) {
    if (ScanKeyCpp(nullptr, nullptr, false)) {
      fuf_flags |= FUF_CANCEL;
      break;
    }
    if (auto *st = DocEntryLinkCpp(&doc, doc_e)) {
      auto *old_doc = DocPut();
      const bool unlock = old_doc && DocLock(*old_doc);
      auto *old_put_doc = task->put_doc;
      task->put_doc = &doc;
      uint64_t found;
      okay = CallHolyC2Checked(reinterpret_cast<uintptr_t>(DocLinkChkHC),
                               reinterpret_cast<uintptr_t>(&doc),
                               reinterpret_cast<uintptr_t>(st), &found);
      task->put_doc = old_put_doc;
      if (unlock)
        DocUnlock(*old_doc);
      if (okay && !found) {
        PutFileLinkCpp(doc.filename.name, nullptr, doc_e->y, false);
        const uint64_t args[]{uint64_t(doc_e->y), reinterpret_cast<uintptr_t>(st)};
        PrintCpp("$RED$ %04d:%s\n$FG$", 2, args);
        res++;
      }
      Free(st);
      if (!okay)
        break;
    } else if (doc_e->Type() == DOCT_ERROR) {
      PutFileLinkCpp(doc.filename.name, nullptr, doc_e->y, false);
      PrintCpp("$RED$ Doc Error\n$FG$", 0, nullptr);
      res++;
    }
  }
  return res;
}

static int64_t LinkChkFile(const char *filename, uint64_t &fuf_flags, bool &okay)
{
  auto *doc = DocReadCpp(filename, DOCF_NO_CURSOR);
  const auto res = doc ? LinkChkDoc(*doc, fuf_flags, okay) : 0;
  DocDelCpp(doc);
  return res;
}

static void LinkChkProgress(const char *fmt, const char *filename, int64_t res)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(filename), uint64_t(res)};
  if (auto *st = MStrPrintCpp(fmt, 2, args)) {
    auto &desc = sys_progresses[1].desc;
    const auto len = StrLen(st);
    const auto n = len < sizeof(desc) ? len : sizeof(desc) - 1;
    MemCpy(desc, st, n);
    desc[n] = 0;
    Free(st);
  }
  _YIELD();
}

extern "C" int64_t LinkChkCpp(const char *files_find_mask, const char *fu_flags)
{
  auto fuf_flags = FileUtilityFlags("+r+$+f+F+O", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, fuf_flags);
  sys_progresses[1].max = 1;
  bool okay = true;
  int64_t res = 0;
  for (auto *tmpde = tmpde1; tmpde && !(fuf_flags & FUF_CANCEL);
       tmpde = tmpde->next) {
    LinkChkProgress("Before %s Broke:%d", tmpde->full_name, res);
    res += LinkChkFile(tmpde->full_name, fuf_flags, okay);
    if (!okay)
      break;
    LinkChkProgress("After %s Broke:%d", tmpde->full_name, res);
  }
  DirTreeDelCpp(tmpde1);
  sys_progresses[1].max = 0;
  if (!okay)
    RethrowHolyC();
  return res;
}
