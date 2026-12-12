#include "SpriteEd.hpp"
#include "../DolDoc/DolDoc.hpp"

extern "C" void SrvCmdLineHC();
extern "C" CJob *TaskExeCpp(CTask *task, CTask *master, const char *src,
                            int64_t flags);
extern "C" void SpriteSideBarTask2HC();

static CSprite *SpriteSideBar2SpriteQue(CDoc &doc, CSprite *head,
                                       int64_t *_cur_elem_num, CTask *mem_task)
{
  const auto &kernel = *SpriteEditorImports();
  auto *res = reinterpret_cast<CSprite *>(
      CAlloc(sizeof(CSprite), mem_task->data_heap));
  if (!res)
    return head;
  res->next = res->last = res;
  int64_t num = 0, cur_elem_num = *_cur_elem_num;
  bool found = false;
  // SpriteSetSettings with a null DC and no outputs only returns the nth
  // element. Walk the usual ordered menu once. Index a reordered menu on
  // the first backward jump, keeping repeated entries independent.
  auto *elem = head->next;
  CSprite **index = nullptr;
  int64_t pos = 0, count = 0;
  for (auto *entry = doc.head.next; entry != &doc.head; entry = entry->next) {
    if (entry->Type() != DOCT_MENU_VAL)
      continue;
    const auto n = reinterpret_cast<const CDocEntry *>(entry)->left_exp;
    if (n < 0)
      continue;
    if (!index && n < pos) {
      if (!count) {
        for (auto *p = head->next; p != head; p = p->next)
          ++count;
        index = reinterpret_cast<CSprite **>(
            MAlloc(count * sizeof(CSprite *), CurrentTask()->data_heap));
        if (index) {
          int64_t i = 0;
          for (auto *p = head->next; p != head; p = p->next)
            index[i++] = p;
        }
      }
      elem = head->next;
      pos = 0;
    }
    if (index)
      elem = n < count ? index[n] : head;
    else
      for (; pos < n && elem != head; ++pos)
        elem = elem->next;
    if (elem == head)
      continue;
    auto *copy = reinterpret_cast<CSprite *>(kernel.MAllocIdent(elem, mem_task));
    if (!copy) {
      Free(index);
      SpriteQueDel(res);
      return head;
    }
    copy->type = (copy->type & SPG_TYPE_MASK) |
                 (entry->type & ATTRF_SEL ? SPF_SEL : 0);
    if (n == cur_elem_num) {
      cur_elem_num = num;
      found = true;
    }
    QueIns(*copy, *res->last);
    ++num;
  }
  *_cur_elem_num = found ? cur_elem_num : num;
  Free(index);
  SpriteQueDel(head);
  return res;
}

extern "C" CSprite *SpriteSideBar2SpriteQueCpp(CDoc &doc, CSprite *head,
                                               int64_t *_cur_elem_num)
{
  return SpriteSideBar2SpriteQue(doc, head, _cur_elem_num, CurrentTask());
}

extern "C" void SpriteSideBarPickNewCpp(CDoc &doc, CSprite *head, int64_t old_num)
{
  const auto &kernel = *SpriteEditorImports();
  const bool unlock = DocLock(doc);
  DocPrintCpp(&doc, "$PURPLE$$TX+CX,\"Sprite SideBar\"$\n"
                    "$LK+PU+CX,\"Click for Help\","
                    "A=\"FI:::/Doc/SpriteSideBar.DD.Z\"$\n\n", 0, nullptr);
  CDocEntryBase *doc_cur_e = nullptr;
  int64_t num = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next, ++num) {
    auto *st = kernel.SpriteElem2Summary(elem);
    if (!st)
      continue;
    const uint64_t args[]{reinterpret_cast<uintptr_t>(st), uint64_t(num)};
    auto *entry = DocPrintCpp(
        &doc, num == old_num ? "$LTRED$$MU-UL,\"%$$Q\",LE=%d$\n" :
                              "$LTBLUE$$MU-UL,\"%$$Q\",LE=%d$\n", 2, args);
    Free(st);
    if (!entry)
      continue;
    const auto selected = elem->type & SPF_SEL ? ATTRF_SEL : 0;
    entry->de_flags = (entry->de_flags & ~uint64_t(ATTRF_SEL)) | selected;
    entry->type = (entry->type & ~ATTRF_SEL) | selected;
    if (num == old_num)
      doc_cur_e = entry;
  }
  const uint64_t arg = num;
  auto *end = DocPrintCpp(&doc, num == old_num ? "$LTRED$$MU-UL,\"END\",LE=%d$\n" :
                                                "$LTBLUE$$MU-UL,\"END\",LE=%d$\n",
                          1, &arg);
  if (num == old_num)
    doc_cur_e = end;
  if (doc_cur_e)
    doc.cur_entry = doc_cur_e;
  if (unlock)
    DocUnlock(doc);
}

extern "C" void SpriteSideBarTask2Cpp(CTask *grand_parent)
{
  auto *parent = CurrentTask()->parent_task;
  const auto &kernel = *SpriteEditorImports();
  for (;;) {
    auto *pu_task = __atomic_load_n(&grand_parent->popup_task, __ATOMIC_ACQUIRE);
    if (kernel.TaskValidate(pu_task)) {
      const auto w = parent->win_right - parent->win_left;
      const auto x = pu_task->win_right + 2;
      WinHorzCpp(x, x + w, parent);
      const auto h = parent->win_bottom - parent->win_top;
      const auto y = pu_task->win_top;
      WinVertCpp(y, y + h, parent);
    }
    kernel.Refresh(1, false);
  }
}

extern "C" void SpriteSideBarTaskCpp(CTask *parent, CSprite **_head,
                                     int64_t *_cur_elem_num)
{
  const auto &kernel = *SpriteEditorImports();
  auto *doc = DocPut();
  if (!doc)
    return;
  SpawnCpp(reinterpret_cast<uintptr_t>(SpriteSideBarTask2HC),
           reinterpret_cast<uint8_t *>(parent), "CSpriteTask", -1,
           CurrentTask(), 0, JOBF_ADD_TO_QUE);
  doc->flags |= DOCF_SIZE_MIN | DOCF_FORM;
  for (;;) {
    SpriteSideBarPickNewCpp(*doc, *_head, *_cur_elem_num);
    kernel.DocHighlightCursor(true, doc);
    kernel.View();
    const bool unlock = DocLock(*doc);
    auto *doc_e = doc->cur_entry;
    if (doc_e->Type() == DOCT_MENU_VAL)
      *_cur_elem_num = reinterpret_cast<CDocEntry *>(doc_e)->left_exp;
    *_head = SpriteSideBar2SpriteQue(*doc, *_head, _cur_elem_num, parent);
    kernel.DocClear(doc, false);
    if (unlock)
      DocUnlock(*doc);
  }
}

CTask *SpriteSideBarStart(CSprite **_head, int64_t *_cur_elem_num)
{
  auto *parent = CurrentTask();
  const uint64_t args[]{reinterpret_cast<uintptr_t>(parent),
                        reinterpret_cast<uintptr_t>(_head),
                        reinterpret_cast<uintptr_t>(_cur_elem_num)};
  auto *src = MStrPrintCpp("SpriteSideBarTask(0x%X,0x%X,0x%X);", 3, args);
  if (!src)
    return nullptr;
  // Keep the asynchronous servant in the Adam hash chain for HolyC lookup.
  auto *task = SpawnCpp(reinterpret_cast<uintptr_t>(SrvCmdLineHC), nullptr,
                        "Servant", -1, parent, 0, JOBF_ADD_TO_QUE);
  if (task && !TaskExeCpp(task, nullptr, src,
                          JOBF_EXIT_ON_COMPLETE | JOBF_FREE_ON_COMPLETE)) {
    KillTask(task);
    task = nullptr;
  }
  Free(src);
  return task;
}

void SpriteSideBarStop(CTask *task, CSprite **_head, int64_t *_cur_elem_num)
{
  const auto &kernel = *SpriteEditorImports();
  if (!kernel.TaskValidate(task))
    return;
  if (auto *doc = kernel.DocPut(task)) {
    const bool unlock = DocLock(*doc);
    if (doc->head.next != &doc->head)
      *_head = SpriteSideBar2SpriteQue(*doc, *_head, _cur_elem_num, CurrentTask());
    KillTask(task, false);
    if (unlock)
      DocUnlock(*doc);
  }
  KillTask(task);
}
