#include "Gr.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../../Kernel/KernelB.hpp"

static void SpriteQueDel(CSprite *head)
{
  for (auto *elem = head->next; elem != head;) {
    auto *next = elem->next;
    Free(elem);
    elem = next;
  }
  Free(head);
}

static CSprite *Sprite2SpriteQue(const uint8_t *elems, size_t available)
{
  if (!elems)
    return nullptr;
  auto *head = reinterpret_cast<CSprite *>(
      CAlloc(sizeof(CSprite), CurrentTask()->data_heap));
  if (!head)
    return nullptr;
  head->next = head->last = head;
  constexpr auto prefix = offsetof(CSprite, type);
  while (available) {
    const auto size = SpriteElemSize(elems, available);
    if (!size)
      break;
    if (!(elems[0] & SPG_TYPE_MASK))
      return head;
    auto *elem = reinterpret_cast<CSprite *>(
        MAlloc(prefix + size, CurrentTask()->data_heap));
    if (!elem)
      break;
    MemCpy(reinterpret_cast<uint8_t *>(elem) + prefix, elems, size);
    elem->last = head->last;
    elem->next = head;
    head->last->next = elem;
    head->last = elem;
    elems += size;
    available -= size;
  }
  SpriteQueDel(head);
  return nullptr;
}

extern "C" CSprite *Sprite2SpriteQueCpp(const uint8_t *elems)
{
  return Sprite2SpriteQue(elems, INT64_MAX);
}

static uint8_t *SpriteQue2Sprite(CSprite *head, int64_t *size, CHeapCtrl *heap)
{
  if (size)
    *size = 0;
  if (!head)
    return nullptr;
  constexpr auto prefix = offsetof(CSprite, type);
  size_t bytes = sizeof(CSpriteBase);
  for (auto *elem = head->next; elem != head; elem = elem->next) {
    const auto *data = reinterpret_cast<const uint8_t *>(elem) + prefix;
    auto extent = SpriteElemSize(data, INT64_MAX - bytes);
    if (!extent || !(*data & SPG_TYPE_MASK))
      return nullptr;
    bytes += extent;
  }
  auto *result = MAlloc(bytes, heap);
  if (!result)
    return nullptr;
  auto *dst = result;
  for (auto *elem = head->next; elem != head; elem = elem->next) {
    const auto *data = reinterpret_cast<const uint8_t *>(elem) + prefix;
    auto extent = SpriteElemSize(data, bytes - (dst - result));
    MemCpy(dst, data, extent);
    dst += extent;
  }
  *dst = SPT_END;
  if (size)
    *size = bytes;
  return result;
}

extern "C" uint8_t *SpriteQue2SpriteCpp(CSprite *head, int64_t *size)
{
  return SpriteQue2Sprite(head, size, CurrentTask()->data_heap);
}

extern "C" void SpriteEdUpdateCpp(CDoc *doc, CDocEntry *doc_ce, CSprite *head)
{
  if (!doc || !doc_ce)
    return;
  const bool unlock = DocLock(*doc);
  if (auto *bin = doc_ce->bin_data) {
    int64_t size;
    auto *data = SpriteQue2Sprite(head, &size, MemTaskHeap(doc->mem_task));
    if (data && uint64_t(size) <= UINT32_MAX) {
      Free(bin->data);
      bin->data = data;
      bin->size = size;
    } else {
      Free(data);
    }
  }
  if (unlock)
    DocUnlock(*doc);
}

static bool SpriteEdTextPopUp(CDoc *doc)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(doc),0};
  return PopUpPrintCpp("DocEd(0x%X,0x%X);", 2, args);
}

extern "C" bool SpriteEdTextCpp(CSprite **_head, int64_t *_cur_elem_num)
{
  if (!_head || !*_head || !_cur_elem_num)
    return false;
  auto *elems = SpriteQue2SpriteCpp(*_head, nullptr);
  if (!elems)
    return false;
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc) {
    Free(elems);
    return false;
  }
  auto *task = CurrentTask();
  auto *old_put = DocPut();
  const uint64_t addr = reinterpret_cast<uintptr_t>(doc);
  StrPrintJoin(doc->filename.name, "AI:0x%X", 1, &addr);
  DocPrintCpp(doc, "//$PURPLE$$TX+CX,\"Sprite Edit as Text\"$$FG$\n"
                   "//$LK+PU+CX,\"Click for Help\","
                   "A=\"FI:::/Doc/SpriteEdText.DD.Z\"$\n\n", 0, nullptr);
  Sprite2CodeCpp(doc, elems);
  Free(elems);

  bool accepted = false;
  while (SpriteEdTextPopUp(doc)) {
    auto *errors = DocNewCpp(nullptr, nullptr);
    if (!errors)
      break;
    task->put_doc = errors;
    DocPrintCpp(errors, "$WW,1$", 0, nullptr);
    int64_t size;
    elems = Code2SpriteCpp(doc, &size);
    auto *head = Sprite2SpriteQue(elems, size);
    Free(elems);
    if (!head)
      SpriteEdTextPopUp(errors);
    task->put_doc = old_put;
    DocDelCpp(errors);
    if (head) {
      SpriteQueDel(*_head);
      *_head = head;
      *_cur_elem_num = 0;
      for (auto *elem = head->next; elem != head; elem = elem->next)
        ++*_cur_elem_num;
      accepted = true;
      break;
    }
  }
  DocDelCpp(doc);
  return accepted;
}
