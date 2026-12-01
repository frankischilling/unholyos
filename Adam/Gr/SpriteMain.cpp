#include "SpriteEd.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../Menu.hpp"

#include <bit>

 extern "C" char *EdSpriteCpp(int64_t bin_num);

constexpr int64_t SPT_INS_SCRN_BITMAP = -3, SPT_INS_TRANSPARENT_SCRN_BITMAP = -4,
                  SPT_ED_MENU = -5, SPT_EXIT = -6;

static int64_t PopUpSpriteMain(CSprite **_head, int64_t *_cur_elem_num,
                               CDoc *doc, CDocEntry *doc_e)
{
  auto *menu = DocNewCpp(nullptr, nullptr);
  if (!menu)
    return DOCM_CANCEL;
  DocPrintCpp(menu, "$PURPLE$$TX+CX,\"Sprite Main Menu\"$\n"
                    "$LK+PU+CX,\"Click for Help\",A=\"FI:::/Doc/SpriteMain.DD.Z\"$\n\n",
              0, nullptr);
  auto *tag = reinterpret_cast<CDocEntry *>(DocPrintCpp(
      menu, "$LTBLUE$$DA+M,A=\"Tag Text:%%s\"$\n\n", 0, nullptr));
  if (tag) {
    tag->data = reinterpret_cast<uint8_t *>(
        StrNew(doc_e->base.tag ? doc_e->base.tag : "", MemTaskHeap(menu->mem_task)));
    SpriteEditorImports()->DocDataFmt(menu, tag, DOCM_CANCEL);
  }

  const uint64_t bitmaps[]{uint64_t(SPT_INS_SCRN_BITMAP),
                           uint64_t(SPT_INS_TRANSPARENT_SCRN_BITMAP)};
  DocPrintCpp(menu, "$MU-UL,\"Color (4-bit)\",LE=SPT_COLOR$\n"
                    "$MU-UL,\"Dither Color (4-bit)\",LE=SPT_DITHER_COLOR$\n"
                    "$MU-UL,\"Thick\",LE=SPT_THICK$\n"
                    "$MU-UL,\"Planar Symmetry\",LE=SPT_PLANAR_SYMMETRY$\n"
                    "\n$MU-UL,\"Point\",LE=SPT_PT$\n"
                    "$MU-UL,\"Line\",LE=SPT_LINE$\n"
                    "$MU-UL,\"Arrow\",LE=SPT_ARROW$\n"
                    "$MU-UL,\"Rect\",LE=SPT_RECT$\n"
                    "$MU-UL,\"Circle\",LE=SPT_CIRCLE$\n"
                    "$MU-UL,\"Ellipse\",LE=SPT_ELLIPSE$\n"
                    "$MU-UL,\"Polygon\",LE=SPT_POLYGON$\n"
                    "$MU-UL,\"Text\",LE=SPT_TEXT$\n"
                    "$MU-UL,\"Text Box\",LE=SPT_TEXT_BOX$\n"
                    "$MU-UL,\"Text Diamond\",LE=SPT_TEXT_DIAMOND$\n"
                    "$MU-UL,\"Flood Fill\",LE=SPT_FLOOD_FILL$\n"
                    "$MU-UL,\"Flood Fill Not Color\",LE=SPT_FLOOD_FILL_NOT$\n"
                    "$MU-UL,\"PolyLine\",LE=SPT_POLYLINE$\n"
                    "$MU-UL,\"PolyPoint\",LE=SPT_POLYPT$\n"
                    "$MU-UL,\"BSpline2\",LE=SPT_BSPLINE2$\n"
                    "$MU-UL,\"BSpline3\",LE=SPT_BSPLINE3$\n"
                    "$MU-UL,\"BSpline2 Closed\",LE=SPT_BSPLINE2_CLOSED$\n"
                    "$MU-UL,\"BSpline3 Closed\",LE=SPT_BSPLINE3_CLOSED$\n"
                    "$MU-UL,\"Insert Scrn-Captured BitMap\",LE=%d$\n"
                    "$MU-UL,\"Insert Transparent Scrn-Captured BitMap\",LE=%d$\n",
              2, bitmaps);
  const uint64_t actions[]{uint64_t(SPT_ED_MENU), uint64_t(SPT_EXIT)};
  DocPrintCpp(menu, "$PURPLE$$MU-UL,\"+] Create or Edit 3D Mesh\",LE=SPT_MESH$\n"
                    "$MU-UL,\"+] Create or Edit Shiftable 3D Mesh\","
                    "LE=SPT_SHIFTABLE_MESH$\n"
                    "$MU-UL,\"+] Convert to BitMap or Edit BitMap\","
                    "LE=SPT_BITMAP$$LTBLUE$\n"
                    "\n$MU-UL,\"Transform On  (for use with 3D icons)\","
                    "LE=SPT_TRANSFORM_ON$\n"
                    "$MU-UL,\"Transform Off (for use with 3D icons)\","
                    "LE=SPT_TRANSFORM_OFF$\n\n"
                    "$PURPLE$$MU-UL,\"+] Sprite Edit Menu\",LE=%d$$LTBLUE$\n"
                    "$MU-UL,\"Exit  Sprite\",LE=%d$\n"
                    "$MU-UL,\"Abort Sprite\",LE=DOCM_CANCEL$\n"
                    "\nRight-Click to get back to this menu.",
              2, actions);
  auto *task = SpriteSideBarStart(_head, _cur_elem_num);
  auto res = PopUpMenuCpp(menu, 0);
  SpriteSideBarStop(task, _head, _cur_elem_num);
  if (tag && tag->data) {
    const auto *st = reinterpret_cast<const char *>(tag->data);
    if (auto *copy = StrNew(st, MemTaskHeap(doc->mem_task))) {
      Free(doc_e->base.tag);
      doc_e->base.tag = copy;
    }
  }
  doc->cur_col = 0;
  DocDelCpp(menu);
  return res;
}

extern "C" int64_t SpriteMainEdCpp(CDoc *doc)
{
  auto *doc_ce = reinterpret_cast<CDocEntry *>(doc->cur_entry);
  auto *bin = doc_ce->bin_data;
  auto *head = bin ? Sprite2SpriteQue(bin->data, bin->size) : nullptr;
  if (!head)
    return SPE_ABORT;
  auto *task = CurrentTask();
  const auto old_de_flags = doc_ce->base.de_flags;
  const auto &kernel = *SpriteEditorImports();
  auto *settings = kernel.SettingsPush(task, 0);
  if (!settings) {
    SpriteQueDel(head);
    return SPE_ABORT;
  }
  kernel.AutoComplete(false);
  kernel.Refresh(2, true);
  int64_t cur_elem_num = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next)
    ++cur_elem_num;
  int64_t xx = (int64_t(doc_ce->base.x) + doc_ce->base.max_col -
                doc->line_start_col) * FONT_WIDTH;
  const int64_t yy = (doc_ce->base.y - doc->top_line_num) * FONT_HEIGHT;

  int64_t res;
  for (;;) {
    task->win_inhibit =
        WIG_TASK_DFT - WIF_SELF_FOCUS - WIF_SELF_BORDER - WIF_SELF_GRAB_SCROLL;
    if (winmgr.fps < std::bit_cast<uint64_t>(10.0))
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
    MemCpy(task->task_title, settings->task_title, sizeof(task->task_title));
    task->border_src = settings->border_src;
    task->title_src = settings->title_src;
    if (doc_ce->base.tag)
      xx -= StrLen(doc_ce->base.tag) * FONT_WIDTH;
    const auto eletype = PopUpSpriteMain(&head, &cur_elem_num, doc, doc_ce);
    if (doc_ce->base.tag)
      xx += StrLen(doc_ce->base.tag) * FONT_WIDTH;
    SpriteEdUpdateCpp(doc, doc_ce, head);
    if (eletype == SPT_ED_MENU) {
      int64_t x, y;
      SpriteSetSettings(head, cur_elem_num, &x, &y);
      task->title_src = TTS_CONST;
      task->border_src = BDS_CONST;
      res = SpriteEdCpp(doc, doc_ce, xx + x, yy + y, &head, &cur_elem_num);
      if (res != SPE_CONT)
        break;
    } else if (eletype == SPT_EXIT || eletype == DOCM_CANCEL) {
      res = eletype == SPT_EXIT ? SPE_EXIT : SPE_ABORT;
      break;
    }
    doc_ce->base.de_flags = old_de_flags;
  }
  kernel.SettingsPop(task, 0);
  doc_ce->base.de_flags = old_de_flags;
  SpriteQueDel(head);
  return res;
}

static void SpriteSelAll(CDocBin &bin)
{
  size_t left = bin.size;
  for (auto *p = bin.data; left && (*p & SPG_TYPE_MASK);) {
    const auto size = SpriteElemSize(p, left);
    if (!size)
      break;
    *p &= SPG_TYPE_MASK;
    p += size;
    left -= size;
  }
}

extern "C" void EdSpriteInsCpp(CDoc *doc)
{
  if (CurrentTask() != doc->mem_task)
    RaiseHolyC(0x7363696870617247ULL); // Graphics
  const auto &kernel = *SpriteEditorImports();
  if (auto *st = EdSpriteCpp(doc->cur_bin_num)) {
    const uint8_t end = SPT_END;
    auto *base = kernel.DocSprite(doc, &end, st);
    Free(st);
    if (base) {
      const bool unlock = DocLock(*doc);
      doc->cur_entry = base;
      doc->cur_col = 0;
      if (unlock)
        DocUnlock(*doc);
      DocRecalc(*doc);
      CDocEntry *doc_ce = reinterpret_cast<CDocEntry *>(base);
      const bool abort = SpriteMainEdCpp(doc) == SPE_ABORT;
      const bool done_unlock = DocLock(*doc);
      if (abort)
        DocEntryDel(*doc, *base);
      else
        SpriteSelAll(*doc_ce->bin_data);
      if (done_unlock)
        DocUnlock(*doc);
    }
  }
  if (!(doc->flags & DOCG_PLAIN))
    kernel.DocBinsValidate(doc);
}

extern "C" void EdSpriteEdCpp(CDoc *doc)
{
  DocLock(*doc);
  auto *doc_ce = reinterpret_cast<CDocEntry *>(doc->cur_entry);
  auto *bin = doc_ce->bin_data;
  if (!bin || !bin->data) {
    DocUnlock(*doc);
    return;
  }
  auto *old_csprite = bin->data;
  const auto old_size = bin->size;
  auto *data = SpriteEditorImports()->MAllocIdent(old_csprite, doc->mem_task);
  if (data)
    bin->data = data;
  DocUnlock(*doc);
  if (!data)
    return;

  const bool abort = SpriteMainEdCpp(doc) == SPE_ABORT;
  const bool unlock = DocLock(*doc);
  if (abort) {
    Free(bin->data);
    bin->data = old_csprite;
    bin->size = old_size;
  } else {
    SpriteSelAll(*bin);
    Free(old_csprite);
  }
  if (unlock)
    DocUnlock(*doc);
}

extern "C" void DocSpriteResourceCpp(CDoc *doc)
{
  if (doc->flags & (DOCF_FORM | DOCG_PLAIN))
    return;
  if (doc->cur_entry->Type() == DOCT_SPRITE)
    EdSpriteEdCpp(doc);
  else
    EdSpriteInsCpp(doc);
}
