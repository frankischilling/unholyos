#include "DolDoc.hpp"
#include "../Ctrls/CtrlsA.hpp"

extern "C" int64_t EdLeftClickLinkCpp(CDoc *doc, CDocEntryBase *entry)
{
  auto *st = DocEntryLinkCpp(doc, entry);
  if (!st)
    return 0;
  const bool popup = entry->de_flags & DOCEF_POPUP;
  DocUnlock(*doc);
  const auto res = popup ? PopUpEdCpp(st, nullptr, nullptr) : EdCpp(st, 0);
  Free(st);
  return res;
}
void DocBorderStatus(CDoc &border, CDoc &doc, void (*callback)(),
                     const char *markup)
{
  if (auto *base = DocPutS(border, markup, StrLen(markup));
      base && (base->de_flags & DOCEF_TAG_CB)) {
    base->user_data = reinterpret_cast<uintptr_t>(&doc);
    reinterpret_cast<CDocEntry *>(base)->tag_cb =
        reinterpret_cast<uintptr_t>(callback);
  }
}

void DocBorderTitle(CDoc &doc, CTask &task, int64_t scroll_len, bool hold)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(hold ? "+H" : ""),
                        STR_LEN - 1, uint64_t(scroll_len)};
  if (auto *base = DocPrintCpp(
          &doc, "$DA%s-TRM-P+BD+RD+CX+IV,LEN=%d,A=\"%%s...\",SCX=%d$", 3, args);
      base && base->Type() == DOCT_DATA) {
    auto &entry = *reinterpret_cast<CDocEntry *>(base);
    entry.data = task.task_title;
    DocDataFmt(doc, entry);
  }
}

extern "C" CDoc *DocBorderNewCpp(CDoc *pdoc)
{
  auto *task = CurrentTask();
  auto *bdoc = DocNewCpp(nullptr, task);
  if (!bdoc)
    return nullptr;
  bdoc->flags |= DOCF_BORDER_DOC;
  if (pdoc) {
    constexpr char right[] = "$CM+H+BY+RX+NC,-7,1$";
    constexpr char far_right[] = "$CM+H+BY+RX+NC,-18,1$";
    constexpr char status[] = "$TX+H+BD+TC,\" \"$";
    constexpr char more[] = "$TX+BD+TC,\"     \"$";
    DocPutS(*bdoc, right, sizeof(right) - 1);
    DocBorderStatus(*bdoc, *pdoc, EdFilterCBHC, status);
    DocBorderStatus(*bdoc, *pdoc, EdOverStrikeCBHC, status);
    DocBorderStatus(*bdoc, *pdoc, EdDollarCBHC, status);
    DocPutS(*bdoc, far_right, sizeof(far_right) - 1);
    DocBorderStatus(*bdoc, *pdoc, EdMoreCBHC, more);
    DocBorderStatus(*bdoc, *pdoc, EdDollarTypeCBHC, status);
  }
  constexpr char top[] = "$CM+H+TY+NC,0,-1$";
  DocPutS(*bdoc, top, sizeof(top) - 1);
  DocBorderTitle(*bdoc, *task, 15, true);
  const uint64_t address = reinterpret_cast<uintptr_t>(task);
  DocPrintCpp(bdoc, "$CM+H+NC,1,0$$TX+H+BD+IV,\"%X\"$", 1, &address);
  constexpr char controls[] = "$TX+H+RX+BD,\"[X]\"$$BK,1$"
                              "$TX+H+LX+BD,\"MENU\"$$BK,0$";
  DocPutS(*bdoc, controls, sizeof(controls) - 1);
  return bdoc;
}

extern "C" void DocTermNewCpp()
{
  auto *task = CurrentTask();
  auto *pdoc = DocNewCpp(nullptr, task);
  if (!pdoc)
    return;
  auto *bdoc = DocBorderNewCpp(pdoc);
  if (!bdoc) {
    DocDelCpp(pdoc);
    return;
  }
  pdoc->max_entries = 4096;
  pdoc->desc = 0x6D726554; // Term
  task->border_src = 1;    // BDS_CUR_DRV
  task->put_doc = task->display_doc = pdoc;
  task->border_doc = bdoc;
  WinScrollsInitCpp(task);
  RawCpp(false);
}
