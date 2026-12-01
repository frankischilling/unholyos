#include "SpriteEd.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../../Kernel/KernelB.hpp"

#include <bit>

extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask, CTask *task);
extern "C" void RegOneTimePopUpCpp(int64_t flag_num, const char *msg);

CSprite *SpriteSetSettings(CSprite *head, int64_t elem_num, int64_t *_xx,
                           int64_t *_yy)
{
  auto *res = head->next;
  int64_t xx = 0, yy = 0;
  while (elem_num > 0 && res != head) {
    if ((res->type & SPG_TYPE_MASK) == SPT_SHIFT) {
      xx += res->p.x1;
      yy += res->p.y1;
    }
    res = res->next;
    --elem_num;
  }
  if (_xx)
    *_xx = xx;
  if (_yy)
    *_yy = yy;
  return res;
}

void SpriteQueDel(CSprite *head)
{
  for (auto *elem = head->next; elem != head;) {
    auto *next = elem->next;
    Free(elem);
    elem = next;
  }
  Free(head);
}

CSprite *Sprite2SpriteQue(const uint8_t *elems, size_t available)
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

static int32_t SpriteCoordAdd(int32_t coord, int64_t delta)
{
  return int32_t(uint32_t(coord) + uint32_t(delta));
}

static void SpriteShiftCoords(uint8_t *ptr, int64_t n, int64_t dx, int64_t dy,
                              int64_t dz, bool xyz)
{
  const auto stride = xyz ? sizeof(CD3I32) : 2 * sizeof(int32_t);
  for (int64_t i = 0; i < n; ++i, ptr += stride) {
    int32_t x, y;
    MemCpy(&x, ptr, sizeof(x));
    MemCpy(&y, ptr + sizeof(x), sizeof(y));
    x = SpriteCoordAdd(x, dx);
    y = SpriteCoordAdd(y, dy);
    MemCpy(ptr, &x, sizeof(x));
    MemCpy(ptr + sizeof(x), &y, sizeof(y));
    if (xyz) {
      int32_t z;
      MemCpy(&z, ptr + sizeof(x) + sizeof(y), sizeof(z));
      z = SpriteCoordAdd(z, dz);
      MemCpy(ptr + sizeof(x) + sizeof(y), &z, sizeof(z));
    }
  }
}

extern "C" void SpriteSetOriginCpp(CSprite *head, int64_t dx, int64_t dy, int64_t dz)
{
  for (auto *tmpg = head->next; tmpg != head; tmpg = tmpg->next) {
    if (!(tmpg->type & SPF_SEL))
      continue;
    auto *body = reinterpret_cast<uint8_t *>(tmpg) + offsetof(CSprite, type);
    switch (tmpg->type & SPG_TYPE_MASK) {
      case SPT_ARROW:
      case SPT_LINE:
      case SPT_PLANAR_SYMMETRY:
      case SPT_RECT:
      case SPT_ROTATED_RECT:
        tmpg->pp.x2 = SpriteCoordAdd(tmpg->pp.x2, dx);
        tmpg->pp.y2 = SpriteCoordAdd(tmpg->pp.y2, dy);
        [[fallthrough]];
      case SPT_PT:
      case SPT_FLOOD_FILL:
      case SPT_FLOOD_FILL_NOT:
      case SPT_TEXT:
      case SPT_TEXT_BOX:
      case SPT_TEXT_DIAMOND:
      case SPT_CIRCLE:
      case SPT_BITMAP:
      case SPT_ELLIPSE:
      case SPT_POLYGON:
        tmpg->p.x1 = SpriteCoordAdd(tmpg->p.x1, dx);
        tmpg->p.y1 = SpriteCoordAdd(tmpg->p.y1, dy);
        break;
      case SPT_POLYLINE:
        SpriteShiftCoords(body + sizeof(CSpriteNumU8s), tmpg->nu.num, dx, dy, 0, false);
        break;
      case SPT_POLYPT:
        tmpg->npu.x = SpriteCoordAdd(tmpg->npu.x, dx);
        tmpg->npu.y = SpriteCoordAdd(tmpg->npu.y, dy);
        break;
      case SPT_BSPLINE2:
      case SPT_BSPLINE3:
      case SPT_BSPLINE2_CLOSED:
      case SPT_BSPLINE3_CLOSED:
        SpriteShiftCoords(body + sizeof(CSpriteNumU8s), tmpg->nu.num, dx, dy, dz, true);
        break;
      case SPT_MESH:
        SpriteShiftCoords(body + sizeof(CSpriteMeshU8s), tmpg->mu.vertex_cnt,
                          dx, dy, dz, true);
        break;
      case SPT_SHIFTABLE_MESH:
        tmpg->pmu.x = SpriteCoordAdd(tmpg->pmu.x, dx);
        tmpg->pmu.y = SpriteCoordAdd(tmpg->pmu.y, dy);
        tmpg->pmu.z = SpriteCoordAdd(tmpg->pmu.z, dz);
        break;
    }
  }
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

static int64_t SpriteQueSelCnt(CSprite *head, bool val = true)
{
  int64_t res = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next)
    if (bool(elem->type & SPF_SEL) == val)
      ++res;
  return res;
}

static int64_t SpriteQueSelAll(CSprite *head, bool val = true)
{
  int64_t res = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next, ++res)
    elem->type = (elem->type & SPG_TYPE_MASK) | (val ? SPF_SEL : 0);
  return res;
}

static int64_t PopUpSpriteEd(CSprite **_head, int64_t *_cur_elem_num)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc, "$PURPLE$$TX+CX,\"Sprite Edit Menu\"$\n"
                   "$LK+PU+CX,\"Click for Help\",A=\"FI:::/Doc/SpriteEd.DD.Z\"$\n\n"
                   "$LTBLUE$$MU-UL,\"Select/Unselect All\",LE=0$\n"
                   "$MU-UL,\"Select Elems\",LE=2$\n"
                   "$MU-UL,\"Select Elems with Rects\",LE=3$\n"
                   "$MU-UL,\"Unsel Elems\",LE=4$\n"
                   "$MU-UL,\"Unsel Elems with Rects\",LE=5$\n\n"
                   "$MU-UL,\"Shift Points\",LE=6$\n"
                   "$MU-UL,\"Shift Points with Rects\",LE=7$\n"
                   "$MU-UL,\"Shift Selected Elems\",LE=8$\n"
                   "$MU-UL,\"Transform Selected Elems\",LE=9$\n\n"
                   "$MU-UL,\"Set Origin\",LE=10$\n"
                   "$MU-UL,\"Insert Shift SubOrigin\",LE=11$\n\n"
                   "$MU-UL,\"Edit as Text\",LE=12$\n"
                   "$MU-UL,\"Insert Clip Sprite's\",LE=13$\n\n"
                   "$PURPLE$$MU-UL,\"+] Sprite Main Menu\",LE=14$$LTBLUE$\n"
                   "$MU-UL,\"Exit  Sprite\",LE=15$\n"
                   "$MU-UL,\"Abort Sprite\",LE=DOCM_CANCEL$", 0, nullptr);
  auto *task = SpriteSideBarStart(_head, _cur_elem_num);
  const auto res = PopUpMenuCpp(doc, 0);
  SpriteSideBarStop(task, _head, _cur_elem_num);
  DocDelCpp(doc);
  return res;
}

static void SpriteEdInsertClip(CDoc *doc, CDocEntry *doc_ce, CSprite *head,
                               int64_t *_cur_elem_num)
{
  constexpr int64_t ARf_CSPRITE_INS_CLIP = 1;
  RegOneTimePopUpCpp(ARf_CSPRITE_INS_CLIP,
                    "You will probably want to shift around\n"
                    "the location of element groups.  Use\n"
                    "'Insert shift sub-origin' after picking the\n"
                    "element to insert before.  Or,\n"
                    "use 'shift points'.\n");
  auto *clip = sys_clip_doc;
  if (!clip)
    return;
  auto *insert_pt = SpriteSetSettings(head, *_cur_elem_num);
  const bool unlock = DocLock(*clip);
  for (auto *entry = clip->head.next; entry != &clip->head; entry = entry->next) {
    if (entry->Type() != DOCT_SPRITE)
      continue;
    auto *bin = reinterpret_cast<CDocEntry *>(entry)->bin_data;
    auto *head2 = bin ? Sprite2SpriteQue(bin->data, bin->size) : nullptr;
    if (!head2)
      continue;
    if (head2->next != head2) {
      for (auto *elem = head2->next; elem != head2; elem = elem->next)
        ++*_cur_elem_num;
      auto *next = head2->next, *last = head2->last;
      insert_pt->last->next = next;
      next->last = insert_pt->last;
      insert_pt->last = last;
      last->next = insert_pt;
    }
    Free(head2);
  }
  if (unlock)
    DocUnlock(*clip);
  SpriteEdUpdateCpp(doc, doc_ce, head);
}

extern "C" int64_t SpriteEdCpp(CDoc *doc, CDocEntry *doc_ce, int64_t x, int64_t y,
                               CSprite **_head, int64_t *_cur_elem_num)
{
  auto *task = CurrentTask();
  const auto old_de_flags = doc_ce->base.de_flags;
  DocUnlock(*doc);
  SpriteQueSelAll(*_head, false);
  int64_t res;
  for (;;) {
    if (winmgr.fps < std::bit_cast<uint64_t>(10.0))
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
    constexpr char menu[] = "Sprite Edit Menu";
    MemCpy(task->task_title, menu, sizeof(menu));
    const auto i = PopUpSpriteEd(_head, _cur_elem_num);
    SpriteEdUpdateCpp(doc, doc_ce, *_head);
    if (i == DOCM_CANCEL || i == SPED_EXIT || i == SPED_MAIN_MENU) {
      res = i == DOCM_CANCEL ? SPE_ABORT : i == SPED_EXIT ? SPE_EXIT : SPE_CONT;
      break;
    }
    constexpr const char *titles[]{
        "Select/Unselect All", " ", "Select", "Select Rects", "Unselect",
        "Unselect Rects", "Shift Points", "Shift Rects", "Shift Selected",
        "Transform Selected", "Set Origin", "Insert Shift SubOrigin",
        "Edit as Text", "Insert Clip", "Main Menu"};
    if (0 <= i && i < SPED_EXIT)
      MemCpy(task->task_title, titles[i], StrLen(titles[i]) + 1);

    int64_t arg1, arg2, xx, yy, msg_code;
    constexpr uint64_t drag = (1ull << MSG_MS_L_UP) | (1ull << MSG_MS_MOVE);
    switch (i) {
      case SPED_SEL_UNSEL_ALL:
        SpriteQueSelAll(*_head, !SpriteQueSelCnt(*_head));
        break;
      case SPED_SET_ORIGIN:
        SpriteQueSelAll(*_head);
        doc_ce->base.de_flags = old_de_flags;
        GetMsgCpp(&arg1, &arg2, 1ull << MSG_MS_L_UP, task);
        SpriteSetOriginCpp(*_head, x - arg1, y - arg2, 0);
        SpriteEdUpdateCpp(doc, doc_ce, *_head);
        SpriteQueSelAll(*_head, false);
        break;
      case SPED_SHIFT_SEL:
        if (!SpriteQueSelCnt(*_head))
          SpriteQueSelAll(*_head);
        doc_ce->base.de_flags = old_de_flags;
        GetMsgCpp(&xx, &yy, 1ull << MSG_MS_L_DOWN, task);
        do {
          msg_code = GetMsgCpp(&arg1, &arg2, drag, task);
          SpriteSetOriginCpp(*_head, arg1 - xx, arg2 - yy, 0);
          xx = arg1;
          yy = arg2;
          SpriteEdUpdateCpp(doc, doc_ce, *_head);
        } while (msg_code != MSG_MS_L_UP);
        if (!SpriteQueSelCnt(*_head, false))
          SpriteQueSelAll(*_head, false);
        break;
      case SPED_SHIFT_SUB_ORIGIN: {
        doc_ce->base.de_flags = old_de_flags;
        auto *insert_pt = SpriteSetSettings(*_head, *_cur_elem_num);
        auto *tmpg = reinterpret_cast<CSprite *>(
            CAlloc(offsetof(CSprite, type) + sizeof(CSpritePt), task->data_heap));
        if (!tmpg)
          break;
        tmpg->type = SPT_SHIFT;
        QueIns(*tmpg, *insert_pt->last);
        GetMsgCpp(&xx, &yy, 1ull << MSG_MS_L_DOWN, task);
        do {
          msg_code = GetMsgCpp(&arg1, &arg2, drag, task);
          tmpg->p.x1 = arg1 - xx;
          tmpg->p.y1 = arg2 - yy;
          SpriteEdUpdateCpp(doc, doc_ce, *_head);
        } while (msg_code != MSG_MS_L_UP);
        ++*_cur_elem_num;
        break;
      }
      case SPED_INS_CLIP:
        SpriteEdInsertClip(doc, doc_ce, *_head, _cur_elem_num);
        break;
      case SPED_TEXT_ED:
        if (SpriteEdTextCpp(_head, _cur_elem_num))
          SpriteEdUpdateCpp(doc, doc_ce, *_head);
        break;
    }
  }
  doc_ce->base.de_flags = old_de_flags;
  return res;
}
