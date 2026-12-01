#include "SpriteBitMap.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../Menu.hpp"

#include <bit>

extern "C" decltype(GrBlotCpp) SpriteGrBlot;
extern "C" decltype(GrPlotCpp) SpriteGrPlot;
extern "C" decltype(GrPlot3Cpp) SpriteGrPlot3;
extern "C" decltype(GrFloodFillCpp) SpriteGrFloodFill;
extern "C" decltype(Color2StrCpp) SpriteColor2Str;
extern "C" decltype(DocFormCpp) SpriteDocForm;
extern "C" decltype(GRWriteCpp) SpriteGRWrite;
extern "C" CDC *SpriteDCCopy(CDC *src, CTask *task);
extern "C" int64_t SpriteGrPrint(CDC *dc, int64_t x, int64_t y, const char *fmt,
                                 const char *text);
extern "C" int64_t GetMsgCpp(int64_t *x, int64_t *y, uint64_t mask,
                             CTask *task);

enum : int64_t
{
  SPBM_EXIT,
  SPBM_MAIN_MENU,
  SPBM_COLOR,
  SPBM_DITHER_COLOR,
  SPBM_WIDTH,
  SPBM_PT,
  SPBM_LINE,
  SPBM_ARROW,
  SPBM_RECT,
  SPBM_CIRCLE,
  SPBM_TEXT,
  SPBM_TEXT_BOX,
  SPBM_TEXT_DIAMOND,
  SPBM_FLOOD_FILL,
  SPBM_FLOOD_FILL_NOT,
  SPBM_POLYLINE,
  SPBM_POLYPT,
  SPBM_COPY,
  SPBM_DELETE,
  SPBM_PASTE,
  SPBM_PASTE_TRANSPARENT,
  SPBM_FIND_AND_REPLACE,
  SPBM_TRIM_TO_EXTENTS,
  SPBM_ADD_OUTLINE,
  SPBM_ETCH,
  SPBM_UNDO,
  SPBM_SAVE_GR
};

constexpr uint32_t bm_border_color =
    ROPF_DITHER | (uint32_t(WHITE) << 16) | BLACK;
constexpr int64_t bm_draw = 2;

bool GrInit4()
{
  return DefineLstLoadCpp(
      "ST_SPRITE_BITMAP_MENU",
      "Exit\0Main Menu\0Color\0Dither Color\0Width\0Point\0Line\0Arrow\0"
      "Rect\0Circle\0Text\0Text Box\0Text Diamond\0Flood Fill\0"
      "Flood Fill Not Color\0PolyLine\0PolyPoint\0Copy\0Delete\0Paste\0"
      "Paste Transparent\0Find and Replace\0Trim to Extents\0Add Outline\0"
      "Etch\0Undo\0Save GR\0",
      nullptr);
}

static int64_t PopUpSpriteBitMap(uint32_t color, int64_t width)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  char buf[STR_LEN];
  SpriteColor2Str(buf, color);
  const bool dither = color & ROPF_DITHER;
  const uint64_t args[] = {reinterpret_cast<uintptr_t>(dither ? "" : buf),
                           uint64_t(SPBM_COLOR),
                           reinterpret_cast<uintptr_t>(dither ? buf : ""),
                           uint64_t(SPBM_DITHER_COLOR),
                           uint64_t(width),
                           uint64_t(SPBM_WIDTH)};
  DocPrintCpp(
      doc,
      "$PURPLE$$TX+CX,\"Sprite BitMap Menu\"$\n"
      "$LK+PU+CX,\"Click for Help\",A=\"FI:::/Doc/SpriteBitMap.DD.Z\"$\n"
      "\n$LTBLUE$$MU-UL,\"Color        %s\",LE=%d$\n"
      "$MU-UL,\"Dither Color %s\",LE=%d$\n"
      "$MU-UL,\"Width        %d\",LE=%d$\n",
      6, args);
  constexpr struct
  {
    const char *label;
    int64_t mode;
  } entries[]{{"Find & Replace Color", SPBM_FIND_AND_REPLACE},
              {"Trim to Extents", SPBM_TRIM_TO_EXTENTS},
              {"Add Outline", SPBM_ADD_OUTLINE},
              {"Etch", SPBM_ETCH},
              {"\n", 0},
              {"Point", SPBM_PT},
              {"Line", SPBM_LINE},
              {"Arrow", SPBM_ARROW},
              {"Rect", SPBM_RECT},
              {"Circle", SPBM_CIRCLE},
              {"Text", SPBM_TEXT},
              {"Text Box", SPBM_TEXT_BOX},
              {"Text Diamond", SPBM_TEXT_DIAMOND},
              {"Flood Fill", SPBM_FLOOD_FILL},
              {"Flood Fill Not Color", SPBM_FLOOD_FILL_NOT},
              {"PolyLine", SPBM_POLYLINE},
              {"PolyPoint", SPBM_POLYPT},
              {"\n", 0},
              {"Copy to Clip", SPBM_COPY},
              {"Delete to Clip", SPBM_DELETE},
              {"Paste Clip", SPBM_PASTE},
              {"Paste Transparent Clip", SPBM_PASTE_TRANSPARENT},
              {"\n", 0},
              {"Save GR File", SPBM_SAVE_GR},
              {"\n", 0},
              {"Undo", SPBM_UNDO}};
  for (const auto &entry : entries) {
    if (!entry.mode)
      DocPrintCpp(doc, entry.label, 0, nullptr);
    else {
      const uint64_t value[]{reinterpret_cast<uintptr_t>(entry.label),
                             uint64_t(entry.mode)};
      DocPrintCpp(doc, "$MU-UL,\"%s\",LE=%d$\n", 2, value);
    }
  }
  const uint64_t done[]{uint64_t(SPBM_MAIN_MENU), uint64_t(SPBM_EXIT),
                        uint64_t(DOCM_CANCEL)};
  DocPrintCpp(doc,
              "\n$PURPLE$$MU-UL,\"]+ Sprite Main Menu\",LE=%d$$LTBLUE$\n"
              "$MU-UL,\"Exit  Sprite\",LE=%d$\n"
              "$MU-UL,\"Abort Sprite\",LE=%d$\n"
              "\nRight-Click to get back to this menu.",
              3, done);
  const auto result = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return result;
}

static void GrBitMapEdPrepPersistentDC(CDC *dc, const CSpriteBitMapExtents &a,
                                       CDC *img)
{
  SpriteEditorImports()->DCFill(dc, TRANSPARENT);
  SpriteGrBlot(dc, a.x1, a.y1, img);
}

static void GrBitMapEdTrimToExtents(CDC *&img, CSpriteBitMapExtents &extents,
                                    uint32_t bkcolor)
{
  int64_t x1 = 0, y1 = 0, x2 = img->width - 1, y2 = img->height - 1;
  const auto filled = [&](int64_t x, int64_t y) {
    const auto c = SpriteGrPeek(img, x, y);
    return c != bkcolor && c != TRANSPARENT;
  };
  for (; y1 < y2; ++y1)
    for (auto x = x1; x <= x2; ++x)
      if (filled(x, y1))
        goto tr_y2;
tr_y2:
  for (; y1 < y2; --y2)
    for (auto x = x1; x <= x2; ++x)
      if (filled(x, y2))
        goto tr_x1;
tr_x1:
  for (; x1 < x2; ++x1)
    for (auto y = y1; y <= y2; ++y)
      if (filled(x1, y))
        goto tr_x2;
tr_x2:
  for (; x1 < x2; --x2)
    for (auto y = y1; y <= y2; ++y)
      if (filled(x2, y))
        goto tr_done;
tr_done:
  if (auto *next = SpriteDCExt(img, x1, y1, x2, y2, nullptr)) {
    extents.x1 += x1;
    extents.y1 += y1;
    extents.x2 += x2 - (img->width - 1);
    extents.y2 += y2 - (img->height - 1);
    SpriteEditorImports()->DCDel(img);
    img = next;
  }
}

static void GrBitMapEdOutline(CDC *img, int64_t width, uint32_t color,
                              uint32_t bkcolor, bool etch)
{
  constexpr int8_t xs[]{-1, 0, 1, -1, 1, -1, 0, 1};
  constexpr int8_t ys[]{-1, -1, -1, 0, 0, 1, 1, 1};
  const auto old_color = img->color;
  img->color = std::bit_cast<CColorROPU32>(etch ? bkcolor : color);
  while (width-- > 0) {
    auto *src =
        SpriteDCExt(img, 0, 0, img->width - 1, img->height - 1, nullptr);
    if (!src)
      break;
    for (int64_t y = 0; y < img->height; ++y)
      for (int64_t x = 0; x < img->width; ++x)
        if ((SpriteGrPeek(src, x, y) == bkcolor) != etch)
          for (unsigned i = 0; i < 8; ++i) {
            const auto c = SpriteGrPeek(src, x + xs[i], y + ys[i]);
            if ((c >= 0 && c != bkcolor) != etch) {
              SpriteGrPlot(img, x, y);
              break;
            }
          }
    SpriteEditorImports()->DCDel(src);
  }
  img->color = old_color;
}

struct CSpriteBitMapEd
{
  CDC *dc, *&img;
  CSpriteBitMapExtents &extents;
  uint32_t bkcolor, color = BLACK;
  int64_t mode = SPBM_LINE, width = 1, x1 = 0, y1 = 0;
  bool down = false;
  CDC *clip = nullptr, *undo = nullptr;
  char *text = nullptr;
};

static bool GrBitMapEdDragMode(int64_t mode)
{
  return (SPBM_LINE <= mode && mode <= SPBM_CIRCLE) || mode == SPBM_COPY ||
         mode == SPBM_DELETE || mode == SPBM_POLYLINE;
}

static CSpriteBitMapExtents GrBitMapEdRect(int64_t x1, int64_t y1, int64_t x2,
                                           int64_t y2)
{
  return {x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2, x1 < x2 ? x2 : x1,
          y1 < y2 ? y2 : y1};
}

static void GrBitMapEdDraw(CSpriteBitMapEd &ed, CDC *dc, int64_t x, int64_t y,
                           bool start = false)
{
  const auto &grf = *SpriteEditorImports();
  const auto x1 = ed.x1 - (dc == ed.img ? ed.extents.x1 : 0);
  const auto y1 = ed.y1 - (dc == ed.img ? ed.extents.y1 : 0);
  const auto r = GrBitMapEdRect(x1, y1, x, y);
  dc->color = std::bit_cast<CColorROPU32>(ed.color);
  if (start)
    dc->thick = ed.width;
  switch (ed.mode) {
  case SPBM_LINE:
  case SPBM_POLYPT:
  case SPBM_POLYLINE:
    dc->thick = ed.width;
    SpriteGrLine3(dc, x1, y1, 0, x, y, 0, 1, 0);
    break;
  case SPBM_ARROW:
    dc->thick = ed.width;
    SpriteGrArrow3(dc, x1, y1, 0, x, y, 0, GR_ARROW_WIDTH, 1, 0);
    break;
  case SPBM_RECT:
    grf.GrRect(dc, r.x1, r.y1, r.x2 - r.x1 + 1, r.y2 - r.y1 + 1);
    break;
  case SPBM_CIRCLE: {
    const auto dx = x - x1, dy = y - y1;
    const auto radius =
        start ? 1
              : F64ToI64(grf.F64Sqrt(F64FromI64(dx * dx + dy * dy)), 0x0C00);
    dc->thick = ed.width;
    SpriteGrCircle3(dc, x1, y1, 0, radius, 1, 0, 0x401921FB54442D18);
    break;
  }
  case SPBM_COPY:
  case SPBM_DELETE:
    dc->color = std::bit_cast<CColorROPU32>(bm_border_color);
    dc->thick = 1;
    grf.GrBorder(dc, r.x1, r.y1, r.x2, r.y2, 1, 0);
    break;
  case SPBM_TEXT:
    SpriteGrPrint(dc, x, y, "%s", ed.text);
    break;
  case SPBM_TEXT_BOX:
    SpriteGrTextBox3(dc, x, y, 0, ed.text, 2);
    break;
  case SPBM_TEXT_DIAMOND:
    SpriteGrTextDiamond3(dc, x, y, 0, ed.text, 2);
    break;
  }
}

static void GrBitMapEdPaste(CSpriteBitMapEd &ed, CDC *dc, int64_t x, int64_t y)
{
  if (ed.mode == SPBM_PASTE) {
    ed.clip->flags |= DCF_NO_TRANSPARENTS;
    SpriteGrBlot(dc, x, y, ed.clip);
    ed.clip->flags &= ~DCF_NO_TRANSPARENTS;
  } else if (auto *copy = SpriteDCCopy(ed.clip, nullptr)) {
    SpriteDCColorChg(copy, ed.bkcolor, TRANSPARENT);
    SpriteGrBlot(dc, x, y, copy);
    SpriteEditorImports()->DCDel(copy);
  }
}

static int64_t GrBitMapEdMenu(CSpriteBitMapEd &ed)
{
  const auto &grf = *SpriteEditorImports();
  auto *task = CurrentTask();
  for (;;) {
    grf.DCFill(ed.dc, TRANSPARENT);
    constexpr char title[] = "Sprite BitMap Menu";
    MemCpy(task->task_title, title, sizeof(title));
    const auto action = PopUpSpriteBitMap(ed.color, ed.width);
    if (action >= 0) {
      const auto *name = DefineSubCpp(action, "ST_SPRITE_BITMAP_MENU");
      MemCpy(task->task_title, name, StrLen(name) + 1);
    }
    switch (action) {
    case DOCM_CANCEL:
      return SPE_ABORT;
    case SPBM_EXIT:
      return SPE_EXIT;
    case SPBM_MAIN_MENU:
      return SPE_CONT;
    case SPBM_COLOR:
    case SPBM_DITHER_COLOR: {
      const auto c = action == SPBM_COLOR
                         ? SpritePopUpColor(nullptr, true, false)
                         : SpritePopUpColorDither(nullptr);
      if (c >= 0)
        ed.color = c;
      break;
    }
    case SPBM_FIND_AND_REPLACE: {
      const auto old = SpritePopUpColor("Find Color\n", true, false);
      if (old >= 0) {
        const auto c = SpritePopUpColor("Replace Color\n", true, false);
        if (c >= 0)
          SpriteDCColorChg(ed.img, old, c);
      }
      break;
    }
    case SPBM_TRIM_TO_EXTENTS:
      GrBitMapEdTrimToExtents(ed.img, ed.extents, ed.bkcolor);
      break;
    case SPBM_ADD_OUTLINE:
    case SPBM_ETCH: {
      const bool etch = action == SPBM_ETCH;
      const auto n =
          SpritePopUpRange(1, 16, etch ? "Etch Width\n" : "Outline Width\n");
      if (n >= 0)
        GrBitMapEdOutline(ed.img, n, ed.color, ed.bkcolor, etch);
      break;
    }
    case SPBM_SAVE_GR: {
      CEdFileName filename;
      MemSet(&filename, 0, sizeof(filename));
      if (SpriteDocForm(reinterpret_cast<uint8_t *>(&filename), "CEdFileName",
                        0, nullptr, nullptr) &&
          *filename.name)
        SpriteGRWrite(filename.name, ed.img,
                      DCSF_COMPRESSED | DCSF_PALETTE_GET);
      break;
    }
    case SPBM_WIDTH: {
      const auto width = SpritePopUpRange(1, 16, "Thick\n");
      if (width >= 0)
        ed.width = width;
      break;
    }
    case SPBM_UNDO:
      if (ed.undo) {
        grf.DCFill(ed.img, ed.bkcolor);
        ed.img->color = {};
        SpriteGrBlot(ed.img, 0, 0, ed.undo);
        grf.DCDel(ed.undo);
        ed.undo = nullptr;
      }
      break;
    default:
      if (SPBM_TEXT <= action && action <= SPBM_TEXT_DIAMOND) {
        Free(ed.text);
        ed.text = PopUpGetStrCpp("Enter text and press <ESC>.\n");
        if (!ed.text || !*ed.text)
          break;
      }
      ed.mode = action;
      grf.DCDel(ed.undo);
      ed.undo = SpriteDCExt(ed.img, 0, 0, ed.img->width - 1, ed.img->height - 1,
                            nullptr);
      if (ed.undo)
        ed.undo->bkcolor = std::bit_cast<CColorROPU32>(ed.bkcolor);
      grf.Refresh(2, true);
      GrBitMapEdPrepPersistentDC(ed.dc, ed.extents, ed.img);
      ed.down = false;
      return bm_draw;
    }
  }
}

int64_t SpriteBitMapEd(CDocEntry *doc_e, CDC *dc, CSpriteBitMapExtents &extents,
                       CDC *&img, uint32_t bkcolor)
{
  const auto &grf = *SpriteEditorImports();
  auto *task = CurrentTask();
  if (!grf.SettingsPush(task, 0))
    return SPE_ABORT;
  const auto old_de_flags = doc_e->base.de_flags;
  doc_e->base.de_flags |= DOCEF_DONT_DRAW;
  CSpriteBitMapEd ed{dc, img, extents, bkcolor};
  const auto prep = [&] { GrBitMapEdPrepPersistentDC(dc, extents, img); };
  int64_t res;
  constexpr uint64_t messages =
      (1ull << MSG_MS_L_DOWN) | (1ull << MSG_MS_L_UP) |
      (1ull << MSG_MS_R_DOWN) | (1ull << MSG_MS_MOVE) | (1ull << MSG_KEY_DOWN);
bm_menu:
  res = GrBitMapEdMenu(ed);
  if (res != bm_draw)
    goto bm_done;
  for (;;) {
    if (kbd.scan_code & SCF_CTRL)
      prep();
    dc->color = std::bit_cast<CColorROPU32>(bm_border_color);
    dc->thick = 1;
    grf.GrBorder(dc, extents.x1 - 1, extents.y1 - 1, extents.x2, extents.y2, 1,
                 0);
    int64_t x, y, msg;
    while ((msg = grf.ScanMsg(&x, &y, messages, task))) {
      const auto ix = x - extents.x1, iy = y - extents.y1;
      const bool paste =
          ed.mode == SPBM_PASTE || ed.mode == SPBM_PASTE_TRANSPARENT;
      const bool text = SPBM_TEXT <= ed.mode && ed.mode <= SPBM_TEXT_DIAMOND;
      switch (msg) {
      case MSG_KEY_DOWN:
        if (x == CH_ESC || x == CH_SHIFT_ESC) {
          res = x == CH_ESC ? SPE_CONT : SPE_ABORT;
          GetMsgCpp(nullptr, nullptr, 1ull << MSG_KEY_UP, task);
          goto bm_done;
        }
        if (x == 't')
          ed.color = TRANSPARENT;
        else if (x == 'c')
          if (auto *screen = SpriteDCScrnCapture(false, nullptr)) {
            ed.color = SpriteGrPeek(screen, ms.pos.x, ms.pos.y) ^ 15;
            grf.DCDel(screen);
          }
        break;
      case MSG_MS_R_DOWN:
        goto bm_menu;
      case MSG_MS_L_DOWN:
        if (ed.mode == SPBM_PT) {
          img->color = std::bit_cast<CColorROPU32>(ed.color);
          img->thick = ed.width;
          SpriteGrPlot3(img, ix, iy, 0);
          prep();
        } else if (ed.mode == SPBM_FLOOD_FILL ||
                   ed.mode == SPBM_FLOOD_FILL_NOT) {
          img->color = std::bit_cast<CColorROPU32>(ed.color);
          SpriteGrFloodFill(img, ix, iy, ed.mode == SPBM_FLOOD_FILL_NOT, 0,
                            nullptr);
          prep();
        } else if (GrBitMapEdDragMode(ed.mode)) {
          if (ed.down && ed.mode == SPBM_POLYLINE)
            break;
          if (ed.down)
            prep();
          ed.x1 = x;
          ed.y1 = y;
          ed.down = true;
          GrBitMapEdDraw(ed, dc, x, y, true);
        } else if (ed.mode == SPBM_POLYPT) {
          ed.x1 = x;
          ed.y1 = y;
          ed.down = true;
          GrBitMapEdDraw(ed, img, ix, iy);
          prep();
        } else if (paste && ed.clip) {
          prep();
          GrBitMapEdPaste(ed, dc, x, y);
        } else if (text) {
          prep();
          GrBitMapEdDraw(ed, dc, x, y);
        }
        break;
      case MSG_MS_MOVE:
        if (ed.down && ed.mode == SPBM_POLYPT) {
          GrBitMapEdDraw(ed, img, ix, iy);
          prep();
          ed.x1 = x;
          ed.y1 = y;
        } else if (text || (ed.down && GrBitMapEdDragMode(ed.mode))) {
          prep();
          GrBitMapEdDraw(ed, dc, x, y);
        } else if (paste && ed.clip) {
          prep();
          GrBitMapEdPaste(ed, dc, x, y);
        }
        break;
      case MSG_MS_L_UP:
        if (ed.mode == SPBM_COPY || ed.mode == SPBM_DELETE) {
          const auto r =
              GrBitMapEdRect(ed.x1 - extents.x1, ed.y1 - extents.y1, ix, iy);
          grf.DCDel(ed.clip);
          ed.clip = SpriteDCExt(img, r.x1, r.y1, r.x2, r.y2, nullptr);
          if (ed.clip)
            ed.clip->bkcolor = std::bit_cast<CColorROPU32>(bkcolor);
          if (ed.mode == SPBM_DELETE) {
            img->color = std::bit_cast<CColorROPU32>(bkcolor);
            grf.GrRect(img, r.x1, r.y1, r.x2 - r.x1 + 1, r.y2 - r.y1 + 1);
          }
          goto bm_menu;
        }
        if (text) {
          GrBitMapEdDraw(ed, img, ix, iy);
          goto bm_menu;
        }
        if (paste && ed.clip) {
          prep();
          GrBitMapEdPaste(ed, img, ix, iy);
          prep();
        } else if (GrBitMapEdDragMode(ed.mode) || ed.mode == SPBM_POLYPT) {
          GrBitMapEdDraw(ed, img, ix, iy);
          prep();
          if (ed.mode == SPBM_POLYLINE) {
            ed.x1 = x;
            ed.y1 = y;
          } else
            ed.down = false;
        }
        break;
      }
    }
    grf.Refresh(1, false);
  }
bm_done:
  grf.DCDel(ed.clip);
  grf.DCDel(ed.undo);
  Free(ed.text);
  grf.DCFill(dc, TRANSPARENT);
  grf.SettingsPop(task, 0);
  doc_e->base.de_flags = old_de_flags;
  return res;
}
