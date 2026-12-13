#include "SpriteBitMap.hpp"
#include "SpriteMesh.hpp"
#include "GrGlbls.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../Menu.hpp"
#include "../../Compiler/CompilerA.hpp"

#include <bit>

extern "C" char *EdSpriteCpp(int64_t bin_num);
extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask,
                             CTask *task);
extern "C" void RegOneTimePopUpCpp(int64_t flag_num, const char *msg);
extern "C" decltype(GrRect3Cpp) SpriteGrRect3;
extern "C" decltype(GrEllipse3Cpp) SpriteGrEllipse3;
extern "C" decltype(GrRegPoly3Cpp) SpriteGrRegPoly3;
extern "C" decltype(GrScaleZoomCpp) SpriteGrScaleZoom;
extern "C" int64_t SpriteGrPrint3(CDC *dc, int64_t x, int64_t y, int64_t z,
                                  const char *fmt, const char *st);
extern "C" decltype(Sprite3Cpp) Sprite3Draw;
extern "C" void SpriteExtentsDraw(const uint8_t *elems, int64_t *x1,
                                  int64_t *x2, int64_t *y1, int64_t *y2);
extern "C" int64_t MeshPopUp2(const char *b1, int64_t n1, const char *b2,
                              int64_t n2, const char *header, const char *footer);

constexpr int64_t SPT_MENU = -2, SPT_INS_SCRN_BITMAP = -3,
                  SPT_INS_TRANSPARENT_SCRN_BITMAP = -4, SPT_ED_MENU = -5,
                  SPT_EXIT = -6;

extern "C" int64_t PopUpSpriteMainCpp(CSprite **_head, int64_t *_cur_elem_num,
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

static constexpr uint64_t sprite_drag =
    (1ull << MSG_MS_L_UP) | (1ull << MSG_MS_MOVE);
static constexpr uint64_t sprite_tau = 0x401921FB54442D18;
static constexpr uint64_t sprite_half_pi = 0x3FF921FB54442D18;
static constexpr uint64_t sprite_f64_sign = 1ull << 63;
static constexpr uint32_t COLORROP_NO_ROP0_MASK = 0xFFFF00FF;

struct CSpriteXY
{
  int64_t x, y;
};

int64_t SpritePopUpRange(int64_t lo, int64_t hi, const char *header)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc, header, 0, nullptr);
  DocPrintCpp(doc, "$LTBLUE$", 0, nullptr);
  for (int64_t i = lo; i <= hi; ++i) {
    const uint64_t value[]{uint64_t(i), uint64_t(i)};
    DocPrintCpp(doc, "$MU,\"%d\",LE=%d$\n", 2, value);
  }
  const auto result = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return result;
}

extern "C" bool PopUpExtentsCpp(int64_t *x1, int64_t *x2, int64_t *y1,
                                int64_t *y2)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return false;
  constexpr const char *fields[]{
      "  $DA,A=\"x1:%%d\"$\n", "  $DA,A=\"x2:%%d\"$\n", "  $DA,A=\"y1:%%d\"$\n",
      "  $DA,A=\"y2:%%d\"$\n\n"};
  int64_t *positions[]{x1, x2, y1, y2};
  for (unsigned i = 0; i < 4; ++i) {
    auto *entry =
        reinterpret_cast<CDocEntry *>(DocPrintCpp(doc, fields[i], 0, nullptr));
    if (entry) {
      entry->raw_type = RT_I64;
      entry->base.de_flags |= DOCEF_DEREF_DATA;
      entry->data = reinterpret_cast<uint8_t *>(positions[i]);
      SpriteEditorImports()->DocDataFmt(doc, entry, DOCM_CANCEL);
    }
  }
  DocPrintCpp(doc,
              " $BT,\"Use These Extents\",LE=TRUE$"
              "$CM,3,0$$BT,\"Drag-Out New Extents\",LE=FALSE$\n\n",
              0, nullptr);
  int64_t res;
  do
    res = PopUpMenuCpp(doc, 0);
  while (res != 0 && res != 1);
  DocDelCpp(doc);
  return res != 0;
}

extern "C" void SpriteScrnInitCpp(CDC *dc, int64_t = 0, int64_t = 0)
{
  const auto &kernel = *SpriteEditorImports();
  const auto old_pen_width = dc->thick;
  const auto old_color = dc->color;
  kernel.Refresh(1, false);
  kernel.DCFill(dc, TRANSPARENT);
  if (dc->flags & DCF_SYMMETRY) {
    dc->flags &= ~DCF_SYMMETRY;
    dc->thick = 1;
    const auto xx = (int64_t(dc->sym.sny) * 8192) >> 32;
    const auto yy = (-int64_t(dc->sym.snx) * 8192) >> 32;
    constexpr uint32_t colors[]{RED, WHITE, BLACK};
    for (int64_t i = 0; i < 3; ++i) {
      dc->color = std::bit_cast<CColorROPU32>(colors[i]);
      SpriteGrLine3(dc, dc->sym.sx - xx, dc->sym.sy - yy, 0, dc->sym.sx + xx,
                    dc->sym.sy + yy, 0, 3, i);
    }
    dc->flags |= DCF_SYMMETRY;
  }
  dc->color = old_color;
  dc->thick = old_pen_width;
}

template <typename Draw>
static CSpriteXY SMDrag(CDC *dc, CSpriteXY pt, Draw draw, bool final = true)
{
  int64_t msg_code;
  do {
    draw(pt);
    msg_code = GetMsgCpp(&pt.x, &pt.y, sprite_drag, nullptr);
    SpriteScrnInitCpp(dc);
  } while (msg_code != MSG_MS_L_UP);
  if (final)
    draw(pt);
  return pt;
}

static CSprite *SMLineFamily(int64_t type, CDC *dc, CSpriteXY org, CSpriteXY p1,
                             uint32_t color)
{
  const auto flags = dc->flags;
  const auto thick = dc->thick;
  const bool symmetry = type == SPT_PLANAR_SYMMETRY;
  if (symmetry) {
    dc->flags &= ~DCF_SYMMETRY;
    dc->thick = 1;
    color = ROPF_DITHER | (uint32_t(WHITE) << 16) | BLACK;
  }
  CSpriteXY lo = p1, hi = p1;
  const auto end = SMDrag(
      dc, p1,
      [&](CSpriteXY p2) {
        dc->color = std::bit_cast<CColorROPU32>(color & COLORROP_NO_ROP0_MASK);
        if (type == SPT_RECT) {
          lo = {p1.x < p2.x ? p1.x : p2.x, p1.y < p2.y ? p1.y : p2.y};
          hi = {p1.x > p2.x ? p1.x : p2.x, p1.y > p2.y ? p1.y : p2.y};
          SpriteGrRect3(dc, lo.x, lo.y, 0, hi.x - lo.x, hi.y - lo.y);
        } else if (type == SPT_ARROW) {
          SpriteGrArrow3(dc, p1.x, p1.y, 0, p2.x, p2.y, 0, GR_ARROW_WIDTH, 1,
                         0);
          hi = p2;
        } else {
          SpriteGrLine3(dc, p1.x, p1.y, 0, p2.x, p2.y, 0, 1, 0);
          hi = p2;
        }
      },
      !symmetry);
  if (symmetry) {
    hi = end;
    dc->flags = (flags & DCF_SYMMETRY) | (dc->flags & ~DCF_SYMMETRY);
    dc->thick = thick;
  }
  auto *res = SpriteElemAlloc(type, sizeof(CSpritePtPt));
  if (res) {
    res->type = type;
    res->p.x1 = uint64_t(lo.x) - org.x;
    res->p.y1 = uint64_t(lo.y) - org.y;
    res->pp.x2 = uint64_t(hi.x) - org.x;
    res->pp.y2 = uint64_t(hi.y) - org.y;
  }
  return res;
}

extern "C" CSprite *SMLineCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                              int64_t arg2, uint32_t color)
{
  return SMLineFamily(SPT_LINE, dc, {x, y}, {arg1, arg2}, color);
}

extern "C" CSprite *SMArrowCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                               int64_t arg2, uint32_t color)
{
  return SMLineFamily(SPT_ARROW, dc, {x, y}, {arg1, arg2}, color);
}

extern "C" CSprite *SMPlanarSymmetryCpp(CDC *dc, int64_t x, int64_t y,
                                        int64_t arg1, int64_t arg2)
{
  return SMLineFamily(SPT_PLANAR_SYMMETRY, dc, {x, y}, {arg1, arg2}, 0);
}

extern "C" CSprite *SMRectCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                              int64_t arg2, uint32_t color)
{
  return SMLineFamily(SPT_RECT, dc, {x, y}, {arg1, arg2}, color);
}

extern "C" CSprite *SMScrnBitMapCpp(int64_t eletype, CDC *dc, CDC *dc2,
                                    int64_t, int64_t, int64_t arg1,
                                    int64_t arg2, uint32_t bm_bkcolor)
{
  const CSpriteXY p1{arg1, arg2};
  const auto &kernel = *SpriteEditorImports();
  auto *task = CurrentTask();
  const auto old_width = dc2->thick;
  dc2->thick = 1;
  dc2->color = std::bit_cast<CColorROPU32>(ROPF_DITHER |
                                           (uint32_t(WHITE) << 16) | BLACK);
  int64_t x1, y1, x2, y2;
  const auto extents = [&](CSpriteXY pt) {
    const int64_t x = int64_t(task->pix_left) + task->scroll_x,
                  y = int64_t(task->pix_top) + task->scroll_y;
    x1 = x + (pt.x < p1.x ? pt.x : p1.x);
    y1 = y + (pt.y < p1.y ? pt.y : p1.y);
    x2 = x + (pt.x > p1.x ? pt.x : p1.x);
    y2 = y + (pt.y > p1.y ? pt.y : p1.y);
  };
  const auto p2 = SMDrag(
      dc, p1,
      [&](CSpriteXY pt) {
        extents(pt);
        kernel.GrBorder(dc2, x1, y1, x2, y2, 1, 0);
      },
      false);

  SpriteScrnInitCpp(dc);
  const auto zoom = F64FromI64(gr.scrn_zoom);
  SpriteGrScaleZoom(kernel.F64Div(std::bit_cast<uint64_t>(1.0), zoom));
  kernel.Refresh(2, true);
  extents(p2);
  auto *screen = SpriteDCScrnCapture(true, nullptr);
  auto *img = screen ? SpriteDCExt(screen, x1, y1, x2, y2, nullptr) : nullptr;
  if (img && eletype == SPT_INS_TRANSPARENT_SCRN_BITMAP)
    SpriteDCColorChg(img, bm_bkcolor, TRANSPARENT);
  SpriteGrScaleZoom(zoom);

  CSprite *res = nullptr;
  if (img) {
    const auto size = size_t(img->width_internal) * img->height;
    res = SpriteElemAlloc(SPT_BITMAP, sizeof(CSpritePtWHU8s), size);
    if (res) {
      res->pwhu.pwh = {{SPT_BITMAP, 0, 0}, img->width, img->height};
      MemCpy(reinterpret_cast<uint8_t *>(&res->pwhu) + sizeof(res->pwhu),
             img->body, size);
    }
  }
  kernel.DCDel(img);
  kernel.DCDel(screen);
  dc2->thick = old_width;
  task->win_inhibit =
      WIG_TASK_DFT - WIF_SELF_FOCUS - WIF_SELF_BORDER - WIF_SELF_GRAB_SCROLL;
  return res;
}

extern "C" CSprite *SMCircleCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                                int64_t arg2, uint32_t color)
{
  const CSpriteXY pt{arg1, arg2};
  int64_t radius = 0;
  SMDrag(dc, pt, [&](CSpriteXY end) {
    const auto dx = uint64_t(pt.x) - end.x, dy = uint64_t(pt.y) - end.y;
    radius = F64ToI64(
        SpriteEditorImports()->F64Sqrt(F64FromI64(dx * dx + dy * dy)), 0x0C00);
    dc->color = std::bit_cast<CColorROPU32>(color & COLORROP_NO_ROP0_MASK);
    SpriteGrCircle3(dc, pt.x, pt.y, 0, radius, 1, 0, sprite_tau);
  });
  auto *res = SpriteElemAlloc(SPT_CIRCLE, sizeof(CSpritePtRad));
  if (res) {
    res->type = SPT_CIRCLE;
    res->p.x1 = uint64_t(pt.x) - x;
    res->p.y1 = uint64_t(pt.y) - y;
    res->pr.radius = radius;
  }
  return res;
}

static CSprite *SMOval(int64_t type, CDC *dc, CSpriteXY org, CSpriteXY pt,
                       int64_t sides, uint32_t color)
{
  const auto &kernel = *SpriteEditorImports();
  const bool polygon = type == SPT_POLYGON;
  CSpriteXY center = pt;
  int64_t width = 0, height = 0;
  const auto extents = [&](CSpriteXY p2) {
    center = {(pt.x + p2.x) >> 1, (pt.y + p2.y) >> 1};
    width = AbsI64(pt.x - p2.x) >> 1;
    height = AbsI64(pt.y - p2.y) >> 1;
  };
  const auto draw = [&](uint64_t angle) {
    dc->color = std::bit_cast<CColorROPU32>(color & COLORROP_NO_ROP0_MASK);
    if (polygon)
      SpriteGrRegPoly3(dc, center.x, center.y, 0, width, height, sides, angle,
                       1, 0, sprite_tau);
    else
      SpriteGrEllipse3(dc, center.x, center.y, 0, width, height, angle, 1, 0,
                       sprite_tau);
  };
  const auto last = SMDrag(
      dc, pt,
      [&](CSpriteXY p2) {
        extents(p2);
        draw(0);
      },
      false);
  extents(last);
  auto *res = SpriteElemAlloc(type, polygon ? sizeof(CSpritePtWHAngSides)
                                            : sizeof(CSpritePtWHAng));
  if (!res)
    return nullptr;
  res->type = type;
  res->p.x1 = uint64_t(center.x) - org.x;
  res->p.y1 = uint64_t(center.y) - org.y;
  res->pwha.pwh.width = width;
  res->pwha.pwh.height = height;
  if (polygon)
    res->pwhas.sides = sides;

  // The second drag uses the fields after narrowing to the packed record.
  center.x = uint64_t(org.x) + res->p.x1;
  center.y = uint64_t(org.y) + res->p.y1;
  width = res->pwha.pwh.width;
  height = res->pwha.pwh.height;
  if (polygon)
    sides = res->pwhas.sides;
  const auto arg = [&](CSpriteXY p2) {
    return kernel.F64Arg(F64FromI64(uint64_t(p2.x) - center.x),
                         F64FromI64(uint64_t(p2.y) - center.y));
  };
  const bool tall = width < height;
  auto angle2 = arg(last);
  if (tall)
    angle2 = kernel.F64Add(angle2, sprite_half_pi | sprite_f64_sign);
  uint64_t angle = 0;
  SMDrag(dc, last, [&](CSpriteXY p2) {
    angle = kernel.F64Add(arg(p2), angle2 ^ sprite_f64_sign) ^ sprite_f64_sign;
    if (tall)
      angle = kernel.F64Add(angle, sprite_half_pi);
    draw(angle);
  });
  auto *data = reinterpret_cast<uint8_t *>(res) + offsetof(CSprite, type);
  MemCpy(data + offsetof(CSpritePtWHAng, angle), &angle, sizeof(angle));
  return res;
}

extern "C" CSprite *SMEllipseCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                                 int64_t arg2, uint32_t color)
{
  return SMOval(SPT_ELLIPSE, dc, {x, y}, {arg1, arg2}, 0, color);
}

extern "C" CSprite *SMPolygonCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                                 int64_t arg2, int64_t sides, uint32_t color)
{
  return SMOval(SPT_POLYGON, dc, {x, y}, {arg1, arg2}, sides, color);
}

extern "C" CSprite *SMPolyLineFamilyCpp(int64_t type, CDC *dc, int64_t x,
                                        int64_t y, int64_t arg1, int64_t arg2,
                                        uint32_t color)
{
  CD2I32 local[16], *points = local;
  int64_t capacity = 16;
  CSpriteXY pt{arg1, arg2};
  auto last = pt;
  int64_t num = 0, msg_code;
  const auto pen = std::bit_cast<CColorROPU32>(color & COLORROP_NO_ROP0_MASK);
  do {
    do {
      dc->color = pen;
      if (num)
        SpriteGrLine3(dc, pt.x, pt.y, 0, last.x, last.y, 0, 1, 0);
      CSpriteXY next;
      msg_code = GetMsgCpp(&next.x, &next.y,
                           sprite_drag | (1ull << MSG_MS_R_UP), nullptr);
      dc->color = std::bit_cast<CColorROPU32>(uint32_t(TRANSPARENT));
      if (num)
        SpriteGrLine3(dc, pt.x, pt.y, 0, last.x, last.y, 0, 1, 0);
      last = next;
    } while (msg_code != MSG_MS_L_UP && msg_code != MSG_MS_R_UP);
    dc->color = pen;
    if (msg_code == MSG_MS_L_UP) {
      if (num)
        SpriteGrLine3(dc, pt.x, pt.y, 0, last.x, last.y, 0, 1, 0);
      if (num == capacity) {
        auto *more = reinterpret_cast<CD2I32 *>(
            MAlloc(2 * capacity * sizeof(CD2I32), CurrentTask()->data_heap));
        if (!more) {
          if (points != local)
            Free(points);
          return nullptr;
        }
        MemCpy(more, points, capacity * sizeof(CD2I32));
        if (points != local)
          Free(points);
        points = more;
        capacity *= 2;
      }
      points[num++] = {int32_t(uint64_t(last.x) - x),
                       int32_t(uint64_t(last.y) - y)};
      pt = last;
    }
  } while (msg_code != MSG_MS_R_UP);

  const bool line = type == SPT_POLYLINE;
  const size_t stride = line ? sizeof(CD2I32) : sizeof(CD3I32);
  auto *res =
      num > (line ? 1 : 2) && num <= INT32_MAX
          ? SpriteElemAlloc(type, sizeof(CSpriteNumU8s), size_t(num) * stride)
          : nullptr;
  if (res) {
    res->type = type;
    res->nu.num = num;
    auto *dst = reinterpret_cast<uint8_t *>(res) + offsetof(CSprite, type) +
                sizeof(CSpriteNumU8s);
    if (line)
      MemCpy(dst, points, num * stride);
    else
      for (int64_t i = 0; i < num; ++i, dst += stride)
        __builtin_memcpy(dst, points + i, sizeof(CD2I32));
  }
  if (points != local)
    Free(points);
  return res;
}

extern "C" CSprite *SMPolyPointCpp(CDC *dc, int64_t x, int64_t y, int64_t arg1,
                                   int64_t arg2, uint32_t color)
{
  CSpriteXY pt{arg1, arg2};
  const int64_t x3 = uint64_t(arg1) - x, y3 = uint64_t(arg2) - y;
  CSpritePolyPt path;
  path.x = x3;
  path.y = y3;
  CDC aux;
  aux.body = reinterpret_cast<uint8_t *>(&path);
  dc->color = std::bit_cast<CColorROPU32>(color & COLORROP_NO_ROP0_MASK);
  int64_t msg_code;
  do {
    CSpriteXY next;
    msg_code = GetMsgCpp(&next.x, &next.y, sprite_drag, nullptr);
    SpriteGrLine3(dc, pt.x, pt.y, 0, next.x, next.y, 0, 1, 0);
    if (!SpriteEditorImports()->Line(&aux, uint64_t(pt.x) - x,
                                     uint64_t(pt.y) - y, 0,
                                     uint64_t(next.x) - x, uint64_t(next.y) - y,
                                     0, SpritePathPlot, 1, 0)) {
      SpritePathFree(path);
      return nullptr;
    }
    pt = next;
  } while (msg_code != MSG_MS_L_UP);
  return SpritePolyPtEncode(path, x3, y3);
}

extern "C" void SMTextFamilyCpp(int64_t eletype, CDoc *doc, CDocEntry *doc_ce,
                                CSprite *head, CDC *dc, int64_t x, int64_t y,
                                int64_t, int64_t, uint32_t color,
                                int64_t *_cur_elem_num, int64_t old_de_flags)
{
  auto *insert_pt = SpriteSetSettings(nullptr, head, *_cur_elem_num);
  doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
  auto *st = PopUpGetStrCpp("Enter text and press <ESC>.\n");
  doc_ce->base.de_flags = old_de_flags;

  if (st && *st) {
    const auto end = SMDrag(
        dc, {0, 0},
        [&](CSpriteXY pt) {
          dc->color =
              std::bit_cast<CColorROPU32>(color & COLORROP_NO_ROP0_MASK);
          switch (eletype) {
          case SPT_TEXT:
            SpriteGrPrint3(dc, pt.x, pt.y, 0, "%s", st);
            break;
          case SPT_TEXT_BOX:
            SpriteGrTextBox3(dc, pt.x, pt.y, 0, st, 2);
            break;
          case SPT_TEXT_DIAMOND:
            SpriteGrTextDiamond3(dc, pt.x, pt.y, 0, st, 2);
            break;
          }
        },
        false);
    const auto size = StrLen(st) + 1;
    if (auto *elem = SpriteElemAlloc(eletype, sizeof(CSpritePtStr), size)) {
      elem->p = {uint8_t(eletype), int32_t(uint64_t(end.x) - x),
                 int32_t(uint64_t(end.y) - y)};
      MemCpy(reinterpret_cast<uint8_t *>(&elem->ps) + sizeof(elem->ps), st,
             size);
      QueIns(*elem, *insert_pt->last);
      SpriteEdUpdateCpp(doc, doc_ce, head);
      ++*_cur_elem_num;
    }
  }
  Free(st);
}

static CSprite *SMBitMapElem(CDC *img, const CSpriteBitMapExtents &a,
                             CSpriteXY org)
{
  const auto size = size_t(img->width_internal) * img->height;
  auto *elem = SpriteElemAlloc(SPT_BITMAP, sizeof(CSpritePtWHU8s), size);
  if (elem) {
    elem->pwhu.pwh = {
        {SPT_BITMAP, int32_t(a.x1 - org.x), int32_t(a.y1 - org.y)},
        img->width,
        img->height};
    MemCpy(reinterpret_cast<uint8_t *>(&elem->pwhu) + sizeof(elem->pwhu),
           img->body, size);
  }
  return elem;
}

static CSpriteBitMapExtents SMDragBitMap(CDC *dc, CSpriteXY pt);

extern "C" int64_t SMBitMapCpp(int64_t eletype, CDoc *doc, CDocEntry *doc_ce,
                               CSprite *head, CDC *dc, int64_t xx, int64_t yy,
                               int64_t arg1, int64_t arg2, uint32_t bkcolor,
                               uint8_t sel, int64_t xx1, int64_t yy1,
                               int64_t xx2, int64_t yy2, int64_t *_cur_elem_num)
{
  const auto &grf = *SpriteEditorImports();
  const CSpriteXY doc_org{xx, yy};
  CSpriteXY org;
  auto *selected = SpriteSetSettings(nullptr, head, *_cur_elem_num, xx, yy,
                                     nullptr, nullptr, &org.x, &org.y);
  org.x = uint64_t(org.x) + xx;
  org.y = uint64_t(org.y) + yy;
  auto a = sel ? SMDragBitMap(dc, {arg1, arg2})
               : CSpriteBitMapExtents{xx1, yy1, xx2, yy2};
  const auto w = uint64_t(a.x2) - a.x1 + 1, h = uint64_t(a.y2) - a.y1 + 1;
  if (a.x1 > a.x2 || a.y1 > a.y2 || !w || !h || w > INT32_MAX - 7 ||
      h > INT32_MAX || a.x2 == INT64_MAX || a.y2 == INT64_MAX)
    return SPE_CONT;
  auto *img = grf.DCNew(w, h, CurrentTask(), false);
  if (!img)
    return SPE_CONT;
  ++a.x2;
  ++a.y2;
  img->color = std::bit_cast<CColorROPU32>(bkcolor);
  grf.GrRect(img, 0, 0, w, h);
  const bool replace =
      selected != head && (selected->type & SPG_TYPE_MASK) == SPT_BITMAP;
  const auto x = org.x - a.x1, y = org.y - a.y1;
  auto *elems = replace ? &selected->type : doc_ce->bin_data->data;
  SpriteSetSettings(img, head, replace ? *_cur_elem_num : 0, x, y);
  const auto draw_org = replace ? org : doc_org;
  Sprite3Draw(img, draw_org.x - a.x1, draw_org.y - a.y1, 0, elems, replace);

  auto *elem = SMBitMapElem(img, a, org);
  if (!elem) {
    grf.DCDel(img);
    return SPE_CONT;
  }
  const auto res = SpriteBitMapEd(doc_ce, dc, a, img, bkcolor);
  if (res != SPE_ABORT) {
    if (auto *edited = SMBitMapElem(img, a, draw_org)) {
      Free(elem);
      elem = edited;
      elem->type = eletype;
    }
  }
  if (replace) {
    QueIns(*elem, *selected->last);
    QueRem(*selected);
    Free(selected);
  } else {
    SpriteQueClear(head);
    QueIns(*elem, *head);
    *_cur_elem_num = 1;
  }
  grf.DCDel(img);
  SpriteEdUpdateCpp(doc, doc_ce, head);
  return res;
}

static CSpriteBitMapExtents SMDragBitMap(CDC *dc, CSpriteXY pt)
{
  CSpriteBitMapExtents a;
  const auto old_width = dc->thick;
  dc->thick = 1;
  const auto extents = [&](CSpriteXY end) {
    a = {end.x < pt.x ? end.x : pt.x, end.y < pt.y ? end.y : pt.y,
         end.x > pt.x ? end.x : pt.x, end.y > pt.y ? end.y : pt.y};
  };
  const auto end = SMDrag(
      dc, pt,
      [&](CSpriteXY end) {
        extents(end);
        dc->color = std::bit_cast<CColorROPU32>(
            ROPF_DITHER | (uint32_t(WHITE) << 16) | BLACK);
        SpriteEditorImports()->GrBorder(dc, a.x1, a.y1, a.x2, a.y2, 1, 0);
      },
      false);
  extents(end);
  dc->thick = old_width;
  return a;
}

static void SMEditMesh(CDoc *doc, CDocEntry *doc_ce, CSprite *head,
                       int64_t &cur_elem_num, bool shiftable, int64_t x,
                       int64_t y)
{
  auto *at = SpriteSetSettings(nullptr, head, cur_elem_num);
  const auto type = at == head ? SPT_END : at->type & SPG_TYPE_MASK;
  const bool replace = type == SPT_MESH || type == SPT_SHIFTABLE_MESH;
  const int64_t z = shiftable && type == SPT_SHIFTABLE_MESH ? at->pmu.z : 0;
  uint8_t *original = nullptr;
  size_t available = 0;
  if (replace) {
    const auto header = type == SPT_MESH
                            ? offsetof(CSpriteMeshU8s, vertex_cnt)
                            : offsetof(CSpritePtMeshU8s, vertex_cnt);
    const auto allocated = MSize(at) - offsetof(CSprite, type);
    const auto extent = SpriteElemSize(&at->type, allocated);
    if (extent < header + 2 * sizeof(int32_t))
      return;
    available = extent - header;
    original = MAlloc(available, CurrentTask()->data_heap);
    if (!original)
      return;
    MemCpy(original, &at->type + header, available);
    int32_t n;
    MemCpy(&n, original, sizeof(n));
    auto *data = original + 2 * sizeof(int32_t);
    const auto dx = (type == SPT_SHIFTABLE_MESH ? at->pmu.x : 0) - x;
    const auto dy = (type == SPT_SHIFTABLE_MESH ? at->pmu.y : 0) - y;
    const auto dz = (type == SPT_SHIFTABLE_MESH ? at->pmu.z : 0) - z;
    for (int32_t i = 0; i < n; ++i, data += sizeof(CD3I32)) {
      CD3I32 p;
      MemCpy(&p, data, sizeof(p));
      p.x = int32_t(uint64_t(p.x) + dx);
      p.y = int32_t(uint64_t(p.y) + dy);
      p.z = int32_t(uint64_t(p.z) + dz);
      MemCpy(data, &p, sizeof(p));
    }
  }
  int64_t size;
  auto *mesh = SpriteMeshEd(original, available, &size, true);
  Free(original);
  if (!mesh)
    return;
  const size_t header = shiftable ? offsetof(CSpritePtMeshU8s, vertex_cnt)
                                  : offsetof(CSpriteMeshU8s, vertex_cnt);
  constexpr size_t counts = 2 * sizeof(int32_t);
  auto *next = size >= int64_t(counts)
                   ? SpriteElemAlloc(shiftable ? SPT_SHIFTABLE_MESH : SPT_MESH,
                                     header + counts, size - counts)
                   : nullptr;
  if (next) {
    if (shiftable) {
      next->type = SPT_SHIFTABLE_MESH;
      next->pmu.x = int32_t(x);
      next->pmu.y = int32_t(y);
      next->pmu.z = int32_t(z);
    } else
      next->type = SPT_MESH;
    MemCpy(&next->type + header, mesh, size);
    QueIns(*next, *at->last);
    if (replace) {
      QueRem(*at);
      Free(at);
    } else
      ++cur_elem_num;
    SpriteEdUpdateCpp(doc, doc_ce, head);
  }
  Free(mesh);
}

extern "C" void SMMeshCpp(CDoc *doc, CDocEntry *doc_ce, CSprite *head,
                          int64_t *_cur_elem_num)
{
  SMEditMesh(doc, doc_ce, head, *_cur_elem_num, false, 0, 0);
}

extern "C" void SMShiftableMeshCpp(CDoc *doc, CDocEntry *doc_ce, CSprite *head,
                                   int64_t x, int64_t y, int64_t arg1,
                                   int64_t arg2, int64_t *_cur_elem_num)
{
  SMEditMesh(doc, doc_ce, head, *_cur_elem_num, true, uint64_t(arg1) - x,
             uint64_t(arg2) - y);
}

extern "C" void SMTaskTitleSetCpp(int64_t eletype)
{
  auto *task = CurrentTask();
  task->title_src = TTS_CONST;
  task->border_src = BDS_CONST;
  const char *title = nullptr;
  if (eletype == SPT_INS_SCRN_BITMAP)
    title = "Insert Scrn BitMap";
  else if (eletype == SPT_INS_TRANSPARENT_SCRN_BITMAP)
    title = "Insert Transparent Scrn BitMap";
  else if (eletype >= 0)
    title = DefineSubCpp(eletype, "ST_SPRITE_ELEM_TYPES");
  if (title) {
    const auto len = StrLen(title);
    const auto size =
        len < sizeof(task->task_title) ? len : sizeof(task->task_title) - 1;
    MemCpy(task->task_title, title, size);
    task->task_title[size] = 0;
  }
}

static CSprite *SMPoint(int64_t type, CSpriteXY org, CSpriteXY pt)
{
  auto *elem = SpriteElemAlloc(type, sizeof(CSpritePt));
  if (elem) {
    elem->type = type;
    elem->p.x1 = uint64_t(pt.x) - org.x;
    elem->p.y1 = uint64_t(pt.y) - org.y;
  }
  return elem;
}

static CSprite *SMColor(uint32_t color)
{
  auto *elem = SpriteElemAlloc(SPT_COLOR, sizeof(CSpriteColor));
  if (elem) {
    elem->type = SPT_COLOR;
    elem->c.color = color;
  }
  return elem;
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
  auto *dc = kernel.DCAlias(nullptr, task);
  auto *dc2 =
      sys_winmgr_task ? kernel.DCAlias(nullptr, sys_winmgr_task) : nullptr;
  if (!dc || !dc2) {
    kernel.DCDel(dc2);
    kernel.DCDel(dc);
    kernel.SettingsPop(task, 0);
    SpriteQueDel(head);
    return SPE_ABORT;
  }
  kernel.AutoComplete(false);
  kernel.Refresh(2, true);
  dc2->flags |= DCF_ON_TOP;
  int64_t cur_elem_num = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next)
    ++cur_elem_num;
  int64_t xx =
      (int64_t(doc_ce->base.x) + doc_ce->base.max_col - doc->line_start_col) *
      FONT_WIDTH;
  const int64_t yy = (doc_ce->base.y - doc->top_line_num) * FONT_HEIGHT;

  int64_t eletype = SPT_MENU, res = SPE_EXIT;
  int64_t bm_bkcolor = TRANSPARENT;
  CSpriteXY org;
  uint32_t color;
  const auto settings_at = [&](int64_t x, int64_t y) {
    auto *at = SpriteSetSettings(dc, head, cur_elem_num, x, y, &color, nullptr,
                                 &org.x, &org.y);
    org.x = uint64_t(org.x) + xx;
    org.y = uint64_t(org.y) + yy;
    return at;
  };
  for (;;) {
    auto *insert_pt = settings_at(xx, yy);
    kernel.DCFill(nullptr, TRANSPARENT);
    if (eletype == SPT_MENU) {
      task->win_inhibit = WIG_TASK_DFT - WIF_SELF_FOCUS - WIF_SELF_BORDER -
                          WIF_SELF_GRAB_SCROLL;
      if (winmgr.fps < std::bit_cast<uint64_t>(10.0))
        doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      MemCpy(task->task_title, settings->task_title, sizeof(task->task_title));
      task->border_src = settings->border_src;
      task->title_src = settings->title_src;
      if (doc_ce->base.tag)
        xx -= StrLen(doc_ce->base.tag) * FONT_WIDTH;
      eletype = PopUpSpriteMainCpp(&head, &cur_elem_num, doc, doc_ce);
      if (doc_ce->base.tag)
        xx += StrLen(doc_ce->base.tag) * FONT_WIDTH;
      insert_pt = settings_at(org.x, org.y);
      SpriteEdUpdateCpp(doc, doc_ce, head);
      if (eletype == SPT_FLOOD_FILL || eletype == SPT_FLOOD_FILL_NOT)
        RegOneTimePopUpCpp(0, "$RED$$BK,1$WARNING:$FG$$BK,0$ This is affected "
                              "by what's underneath\n"
                              "when it is drawn.  You will probably want to\n"
                              "convert it to a bitmap.\n\n"
                              "A tip on artistry you might consider\n"
                              "is using lines to fill regions because\n"
                              "brush strokes look cool.\n");
      if (eletype == SPT_PLANAR_SYMMETRY)
        RegOneTimePopUpCpp(2, "Right-click to turn-off symmetry.\n");
      doc_ce->base.de_flags = old_de_flags;
    }
    SMTaskTitleSetCpp(eletype);
    if (eletype == SPT_ED_MENU) {
      res = SpriteEdCpp(doc, doc_ce, org.x, org.y, &head, &cur_elem_num);
      doc_ce->base.de_flags = old_de_flags;
      if (res == SPE_CONT) {
        eletype = SPT_MENU;
        continue;
      }
      eletype = res == SPE_EXIT ? SPT_EXIT : DOCM_CANCEL;
    }

    int64_t sides = 0;
    CSprite *elem = nullptr;
    switch (eletype) {
    case SPT_COLOR: {
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      const auto selected = SpritePopUpColor(nullptr, true, false);
      if (selected >= 0)
        elem = SMColor(selected);
      eletype = SPT_MENU;
      break;
    }
    case SPT_DITHER_COLOR: {
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      const auto selected = SpritePopUpColorDither(nullptr);
      if (selected >= 0) {
        const auto pen = std::bit_cast<CColorROPU32>(uint32_t(selected));
        elem = SpriteElemAlloc(SPT_DITHER_COLOR, sizeof(CSpriteDitherColor));
        if (elem) {
          elem->type = SPT_DITHER_COLOR;
          elem->d.dither_color = pen.c0.color | (uint16_t(pen.c1.color) << 8);
        }
      }
      eletype = SPT_MENU;
      break;
    }
    case SPT_THICK: {
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      const auto selected = SpritePopUpRange(1, 16, "Thick\n");
      if (selected >= 1) {
        elem = SpriteElemAlloc(SPT_THICK, sizeof(CSpriteT));
        if (elem) {
          elem->type = SPT_THICK;
          elem->t.thick = selected;
        }
      }
      eletype = SPT_MENU;
      break;
    }
    case SPT_INS_SCRN_BITMAP:
    case SPT_INS_TRANSPARENT_SCRN_BITMAP:
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      if (eletype == SPT_INS_TRANSPARENT_SCRN_BITMAP)
        bm_bkcolor =
            SpritePopUpColor("Color to Become Transparent\n\n", true, false);
      if (eletype == SPT_INS_TRANSPARENT_SCRN_BITMAP && bm_bkcolor < 0) {
        eletype = SPT_MENU;
        break;
      }
      PopUpOkCpp("Drag-out a rect for the extents of the\nbitmap.\n", nullptr);
      task->win_inhibit = (WIG_TASK_DFT | WIF_FOCUS_TASK_MS_L |
                           WIF_FOCUS_TASK_MS_R | WIF_FOCUS_TASK_BORDER) -
                          WIF_SELF_FOCUS - WIF_SELF_GRAB_SCROLL;
      break;
    case SPT_TRANSFORM_ON:
    case SPT_TRANSFORM_OFF:
      elem = SpriteElemAlloc(SPT_TRANSFORM_ON, sizeof(CSpriteBase));
      if (elem)
        elem->type = eletype;
      eletype = SPT_MENU;
      break;
    case SPT_POLYGON:
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      sides = SpritePopUpRange(3, 16, "Num of Sides\n");
      if (sides < 3)
        eletype = SPT_MENU;
      break;
    case SPT_TEXT:
    case SPT_TEXT_BOX:
    case SPT_TEXT_DIAMOND:
      SMTextFamilyCpp(eletype, doc, doc_ce, head, dc, xx, yy, 0, 0, color,
                      &cur_elem_num, old_de_flags);
      eletype = SPT_MENU;
      break;
    case SPT_MESH:
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      SMMeshCpp(doc, doc_ce, head, &cur_elem_num);
      eletype = SPT_MENU;
      break;
    case SPT_SHIFTABLE_MESH: {
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      static constexpr char prompt[] =
          "Study the $LK,\"X-Caliber\",A=\"FF:::/PersonalMenu.DD.Z,X-Caliber\"$ icon.\n\n"
          "It has black rectangle background with stars.  The\n"
          "mesh is in front and rotates.  To keep the background\n"
          "rectangle from rotating, "
          "$GREEN$TRANSFORM OFF$FG$ has been used.\n\n"
          "The X-Caliber mesh has a different origin for rotation.\n"
          "To avoid clipping, it also has also been moved in the\n"
          "negative Z direction by editing the sprite as text\n"
          "and changing the first vector.\n\n"
          "For the mesh you are creating, use same origin as\n"
          "the rest of the sprite?  If $GREEN$YES$FG$, you can always\n"
          "shift the mesh origin point in the sprite edit menu.\n";
      if (MeshPopUp2("YES", 1, "NO", 0, prompt, nullptr) > 0) {
        doc_ce->base.de_flags = old_de_flags;
        SMShiftableMeshCpp(doc, doc_ce, head, org.x, org.y, org.x, org.y,
                           &cur_elem_num);
        eletype = SPT_MENU;
      } else
        PopUpOkCpp("Select Origin.\n", nullptr);
      break;
    }
    case SPT_BITMAP: {
      doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
      bm_bkcolor = SpritePopUpColor("Background Color\n\n", true, false);
      if (bm_bkcolor < 0) {
        eletype = SPT_MENU;
        break;
      }
      CSpriteBitMapExtents a;
      SpriteExtentsDraw(bin->data, &a.x1, &a.x2, &a.y1, &a.y2);
      if (a.x1 > a.x2 || a.y1 > a.y2)
        a = {};
      if (PopUpExtentsCpp(&a.x1, &a.x2, &a.y1, &a.y2)) {
        doc_ce->base.de_flags = old_de_flags;
        a.x1 = uint64_t(a.x1) + xx;
        a.x2 = uint64_t(a.x2) + xx;
        a.y1 = uint64_t(a.y1) + yy;
        a.y2 = uint64_t(a.y2) + yy;
        res = SMBitMapCpp(eletype, doc, doc_ce, head, dc, xx, yy, 0, 0,
                          bm_bkcolor, false, a.x1, a.y1, a.x2, a.y2,
                          &cur_elem_num);
        if (res == SPE_EXIT)
          goto ei_done;
        eletype = SPT_MENU;
      }
      break;
    }
    case SPT_EXIT:
    case DOCM_CANCEL:
    case SPT_PT:
    case SPT_LINE:
    case SPT_ARROW:
    case SPT_PLANAR_SYMMETRY:
    case SPT_RECT:
    case SPT_CIRCLE:
    case SPT_ELLIPSE:
    case SPT_POLYPT:
    case SPT_POLYLINE:
    case SPT_BSPLINE2:
    case SPT_BSPLINE3:
    case SPT_BSPLINE2_CLOSED:
    case SPT_BSPLINE3_CLOSED:
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT:
      break;
    default:
      eletype = SPT_MENU;
      break;
    }
    doc_ce->base.de_flags = old_de_flags;

    if (eletype != SPT_MENU) {
      insert_pt = settings_at(xx, yy);
      SpriteScrnInitCpp(dc, org.x, org.y);
      if (eletype == SPT_EXIT || eletype == DOCM_CANCEL) {
        res = eletype == SPT_EXIT ? SPE_EXIT : SPE_ABORT;
        break;
      }
      CSpriteXY pt;
      constexpr uint64_t mask = (1ull << MSG_KEY_DOWN) | (1ull << MSG_MS_R_UP) |
                                (1ull << MSG_MS_L_DOWN);
      const auto msg_code = GetMsgCpp(&pt.x, &pt.y, mask, task);
      if (msg_code == MSG_KEY_DOWN) {
        if (pt.x == CH_ESC || pt.x == CH_SHIFT_ESC) {
          res = pt.x == CH_ESC ? SPE_EXIT : SPE_ABORT;
          break;
        }
        if (pt.x == 't')
          elem = SMColor(TRANSPARENT);
        else if (pt.x == 'c') {
          if (auto *screen = SpriteDCScrnCapture(false, nullptr)) {
            elem = SMColor(SpriteGrPeek(screen, ms.pos.x, ms.pos.y) ^ 15);
            kernel.DCDel(screen);
          }
        }
      } else if (msg_code == MSG_MS_R_UP) {
        if (eletype == SPT_PLANAR_SYMMETRY) {
          elem = SpriteElemAlloc(SPT_PLANAR_SYMMETRY, sizeof(CSpritePtPt));
          if (elem)
            elem->type = SPT_PLANAR_SYMMETRY;
        }
        eletype = SPT_MENU;
      } else if (msg_code == MSG_MS_L_DOWN) {
        switch (eletype) {
        case SPT_LINE:
        case SPT_ARROW:
        case SPT_PLANAR_SYMMETRY:
        case SPT_RECT:
          elem = SMLineFamily(eletype, dc, org, pt, color);
          if (eletype == SPT_PLANAR_SYMMETRY)
            eletype = SPT_MENU;
          break;
        case SPT_CIRCLE:
          elem = SMCircleCpp(dc, org.x, org.y, pt.x, pt.y, color);
          break;
        case SPT_BITMAP:
          res = SMBitMapCpp(eletype, doc, doc_ce, head, dc, xx, yy, pt.x, pt.y,
                            bm_bkcolor, true, 0, 0, 0, 0, &cur_elem_num);
          if (res == SPE_EXIT)
            goto ei_done;
          eletype = SPT_MENU;
          break;
        case SPT_INS_SCRN_BITMAP:
        case SPT_INS_TRANSPARENT_SCRN_BITMAP:
          elem = SMScrnBitMapCpp(eletype, dc, dc2, org.x, org.y, pt.x, pt.y,
                                 bm_bkcolor);
          eletype = SPT_MENU;
          break;
        case SPT_ELLIPSE:
        case SPT_POLYGON:
          elem = SMOval(eletype, dc, org, pt, sides, color);
          if (eletype == SPT_POLYGON)
            eletype = SPT_MENU;
          break;
        case SPT_PT:
        case SPT_FLOOD_FILL:
        case SPT_FLOOD_FILL_NOT:
          elem = SMPoint(eletype, org, pt);
          break;
        case SPT_POLYLINE:
        case SPT_BSPLINE2:
        case SPT_BSPLINE3:
        case SPT_BSPLINE2_CLOSED:
        case SPT_BSPLINE3_CLOSED:
          elem =
              SMPolyLineFamilyCpp(eletype, dc, org.x, org.y, pt.x, pt.y, color);
          break;
        case SPT_POLYPT:
          elem = SMPolyPointCpp(dc, org.x, org.y, pt.x, pt.y, color);
          break;
        case SPT_SHIFTABLE_MESH:
          GetMsgCpp(nullptr, nullptr, 1ull << MSG_MS_L_UP, task);
          doc_ce->base.de_flags |= DOCEF_DONT_DRAW;
          SMShiftableMeshCpp(doc, doc_ce, head, org.x, org.y, pt.x, pt.y,
                             &cur_elem_num);
          doc_ce->base.de_flags = old_de_flags;
          eletype = SPT_MENU;
          break;
        }
      }
    }
    if (elem) {
      QueIns(*elem, *insert_pt->last);
      SpriteEdUpdateCpp(doc, doc_ce, head);
      ++cur_elem_num;
    }
  }
ei_done:
  kernel.DCFill(nullptr, TRANSPARENT);
  kernel.SettingsPop(task, 0);
  doc_ce->base.de_flags = old_de_flags;
  kernel.DCDel(dc2);
  kernel.DCDel(dc);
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
