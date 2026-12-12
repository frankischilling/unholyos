#include "../../Kernel/KernelB.hpp"
#include "Gr.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"

static int64_t GrFillPoly3Pass(CDC &dc, int64_t n, const CD3I32 *poly,
                               bool reflect)
{
  auto vertex = [&](const CD3I32 &p) {
    CD3I64 v{p.x, p.y, p.z};
    if (dc.flags & DCF_TRANSFORMATION)
      DCTransformPoint(dc, v);
    if (reflect)
      DCReflectCpp(&dc, &v.x, &v.y, &v.z);
    return CD3I32{int32_t(v.x), int32_t(v.y), int32_t(v.z)};
  };
  auto p1 = vertex(poly[0]), p2 = vertex(poly[1]);
  int64_t res = 0;
  for (int64_t i = 2; i < n; i++) {
    auto p3 = vertex(poly[i]);
    res += GrFillTri0Cpp(&dc, &p1, &p2, &p3);
    p2 = p3;
  }
  return res;
}

extern "C" int64_t GrFillPoly3Cpp(CDC *dc, int64_t n, const CD3I32 *poly)
{
  if (!dc)
    dc = gr.dc;
  if (n < 3)
    return 0;
  int64_t res = 0;
  if (dc->flags & DCF_SYMMETRY)
    res = GrFillPoly3Pass(*dc, n, poly, true);
  if (!(dc->flags & DCF_JUST_MIRROR))
    res += GrFillPoly3Pass(*dc, n, poly, false);
  return res;
}

extern "C" int64_t GrRectBCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                              int64_t y2)
{
  if (x2 < x1) {
    auto x = x1;
    x1 = x2;
    x2 = x;
  }
  if (y2 < y1) {
    auto y = y1;
    y1 = y2;
    y2 = y;
  }
  return GrRectCpp(dc, x1, y1, static_cast<uint64_t>(x2) - x1 + 1,
                   static_cast<uint64_t>(y2) - y1 + 1);
}

extern "C" int64_t GrRect3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              int64_t w, int64_t h)
{
  int32_t x1 = x, x2 = uint64_t(x) + w, y1 = y, y2 = uint64_t(y) + h;
  int32_t z1 = z;
  CD3I32 poly[4]{{x1, y1, z1}, {x2, y1, z1}, {x2, y2, z1}, {x1, y2, z1}};
  return GrFillPoly3Cpp(dc, 4, poly);
}

extern "C" void GrBorderCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                            int64_t y2, int64_t step, int64_t start)
{
  GrLine3Cpp(dc, x1, y1, 0, x2, y1, 0, step, start);
  GrLine3Cpp(dc, x2, y1, 0, x2, y2, 0, step, start);
  GrLine3Cpp(dc, x2, y2, 0, x1, y2, 0, step, start);
  GrLine3Cpp(dc, x1, y2, 0, x1, y1, 0, step, start);
}

static bool GrArrow3Pass(CDC *dc, const CD3I64 &p1, const CD3I64 &p2,
                         uint64_t w, int64_t step, int64_t start)
{
  bool res =
      Line(dc, p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, GrPlot3Cpp, step, start);
  uint64_t dx = uint64_t(p2.x) - p1.x, dy = uint64_t(p2.y) - p1.y;
  auto d = F64SqrtBits(F64FromI64(dx * dx + dy * dy));
  if (d) {
    d = F64DivBits(F64MulBits(w, F64FromI64(dc->thick)), d);
    const auto xx = F64MulBits(F64FromI64(dx), d);
    const auto yy = F64MulBits(F64FromI64(dy), d);
    constexpr uint64_t sign = 1ULL << 63, half = 0x3FE0000000000000;
    const auto x = F64AddBits(F64FromI64(p2.x), xx ^ sign);
    const auto y = F64AddBits(F64FromI64(p2.y), yy ^ sign);
    auto coord = [=](uint64_t base, uint64_t offset) {
      return F64ToI64(F64AddBits(F64AddBits(base, offset), half), 0x0C00);
    };
    res |= Line(dc, coord(x, yy), coord(y, xx ^ sign), p2.z, p2.x, p2.y, p2.z,
                GrPlot3Cpp, step, 0);
    res |= Line(dc, coord(x, yy ^ sign), coord(y, xx), p2.z, p2.x, p2.y, p2.z,
                GrPlot3Cpp, step, 0);
  }
  return res;
}

extern "C" bool GrArrow3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                            int64_t x2, int64_t y2, int64_t z2, uint64_t w,
                            int64_t step, int64_t start)
{
  if (!dc)
    dc = gr.dc;
  CD3I64 p1{x1, y1, z1}, p2{x2, y2, z2};
  const auto was_transform = dc->flags & DCF_TRANSFORMATION;
  if (was_transform) {
    DCTransformPoint(*dc, p1);
    DCTransformPoint(*dc, p2);
    dc->flags &= ~DCF_TRANSFORMATION;
  }
  const auto was_symmetry = dc->flags & DCF_SYMMETRY;
  bool res = false;
  if (was_symmetry) {
    auto m1 = p1, m2 = p2;
    DCReflectCpp(dc, &m1.x, &m1.y, &m1.z);
    DCReflectCpp(dc, &m2.x, &m2.y, &m2.z);
    dc->flags &= ~DCF_SYMMETRY;
    res = GrArrow3Pass(dc, m1, m2, w, step, start);
  }
  if (!was_symmetry || !(dc->flags & DCF_JUST_MIRROR))
    res |= GrArrow3Pass(dc, p1, p2, w, step, start);
  dc->flags |= was_transform | was_symmetry;
  return res;
}

extern "C" bool GrTextBox3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                              const char *s, int64_t border)
{
  constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;
  if (!s)
    return false;
  if (!dc)
    dc = gr.dc;
  CD3I64 p{x1, y1, z1};
  if (dc->flags & DCF_TRANSFORMATION)
    DCTransformPoint(*dc, p);

  int64_t w = 0, w_max = 0, h = FONT_HEIGHT;
  for (auto *ptr = s; *ptr; ptr++) {
    if (*ptr == '\t')
      w = (w + FONT_WIDTH + 8 * FONT_WIDTH - 1) & -8 * FONT_WIDTH;
    else if (*ptr == '\n') {
      if (w > w_max)
        w_max = w;
      w = 0;
      h += FONT_HEIGHT;
    } else
      w += FONT_WIDTH;
  }
  if (w > w_max)
    w_max = w;
  auto res = GrPutS(dc, p.x, p.y, s);
  int64_t l = uint64_t(p.x) - border, r = uint64_t(p.x) + w_max + border,
          t = uint64_t(p.y) - border, b = uint64_t(p.y) + h + border;
  res |= GrLineCpp(dc, l, t, r, t, 1, 0);
  res |= GrLineCpp(dc, l, b, r, b, 1, 0);
  res |= GrLineCpp(dc, l, t, l, b, 1, 0);
  res |= GrLineCpp(dc, r, t, r, b, 1, 0);
  return res != 0;
}

extern "C" bool GrTextDiamond3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                                  const char *_s, int64_t border)
{
  constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;
  constexpr uint64_t DIAMOND_SLOPE_MAX = 0x4006000000000001; // HolyC literal 2.75
  if (!_s)
    return false;
  if (!dc)
    dc = gr.dc;
  CD3I64 p{x1, y1, z1};
  if (dc->flags & DCF_TRANSFORMATION)
    DCTransformPoint(*dc, p);

  auto *s = StrNew(_s, CurrentTask()->data_heap);
  if (!s)
    return false;
  int64_t h = FONT_HEIGHT;
  auto *ptr = s;
  for (; *ptr; ptr++) {
    if (*ptr == '\r' || *ptr == '\t')
      *ptr = ' ';
    else if (*ptr == '\n') {
      *ptr = 0;
      h += FONT_HEIGHT;
    }
  }
  auto *ptr_end = ptr + 1;
  int64_t y = uint64_t(p.y) - (h >> 1), res = 0;
  int64_t dx = FONT_WIDTH + uint64_t(border), dy = dx + uint64_t(h >> 1);
  const auto slope_min = F64DivBits(F64FromI64(1), DIAMOND_SLOPE_MAX);
  auto ceil = [](uint64_t n) { return F64ToI64(n, 0x0800); };
  auto max = [](int64_t a, int64_t b) { return a > b ? a : b; };
  ptr = s;
  while (ptr != ptr_end) {
    char *st = ptr;
    ptr += StrLen(st) + 1;
    StrUtilCpp(st, SUF_REM_LEADING | SUF_REM_TRAILING);
    int64_t w = (StrLen(st) * FONT_WIDTH) >> 1;
    res |= GrPutS(dc, uint64_t(p.x) - w, y, st);
    if (w) {
      w += uint64_t(border);
      int64_t dx_old, dy_old;
      do {
        dx_old = dx;
        dy_old = dy;
        auto m = F64DivBits(F64FromI64(dx), F64FromI64(dy));
        if (F64CompareBits(m, slope_min) < 0) {
          dy = max(dy, ceil(F64MulBits(DIAMOND_SLOPE_MAX, F64FromI64(dx))));
          m = slope_min;
        } else if (F64CompareBits(m, DIAMOND_SLOPE_MAX) > 0) {
          dy = max(dy, ceil(F64DivBits(F64FromI64(dx), DIAMOND_SLOPE_MAX)));
          m = DIAMOND_SLOPE_MAX;
        }
        dx = max(
            dx, uint64_t(w) +
                    ceil(F64MulBits(m, F64FromI64(AbsI64(uint64_t(y) - p.y)))));
        dx = max(
            dx, uint64_t(w) +
                    ceil(F64MulBits(m, F64FromI64(AbsI64(uint64_t(y) +
                                                         FONT_HEIGHT - p.y)))));
      } while (dx != dx_old || dy != dy_old);
    }
    y += uint64_t(FONT_HEIGHT);
  }
  Free(s);

  int64_t l = uint64_t(p.x) - dx, r = uint64_t(p.x) + dx,
          t = uint64_t(p.y) - dy, b = uint64_t(p.y) + dy;
  res |= GrLineCpp(dc, p.x, t, r, p.y, 1, 0);
  res |= GrLineCpp(dc, r, p.y, p.x, b, 1, 0);
  res |= GrLineCpp(dc, p.x, b, l, p.y, 1, 0);
  res |= GrLineCpp(dc, l, p.y, p.x, t, 1, 0);
  return res != 0;
}

static int64_t Gr3MeshPass(CDC *dc, int64_t vertex_cnt, CD3I32 *p,
                           int64_t tri_cnt, const CMeshTri *tri, bool mirror)
{
  int64_t res = 0;
  for (int64_t i = 0; i < tri_cnt; i++, tri++) {
    int32_t n0, n1, n2;
    auto indices = [&]() {
      n0 = tri->nums[0];
      n1 = tri->nums[mirror ? 2 : 1];
      n2 = tri->nums[mirror ? 1 : 2];
      return n0 >= 0 && n0 < vertex_cnt && n1 >= 0 && n1 < vertex_cnt &&
             n2 >= 0 && n2 < vertex_cnt;
    };
    if (!indices())
      continue;
    if (dc->lighting == DCLightingHC)
      DCLightingCpp(dc, p + n0, p + n1, p + n2, tri->color);
    else {
      CallHolyC5(reinterpret_cast<uintptr_t>(dc->lighting),
                 reinterpret_cast<uintptr_t>(dc),
                 reinterpret_cast<uintptr_t>(p + n0),
                 reinterpret_cast<uintptr_t>(p + n1),
                 reinterpret_cast<uintptr_t>(p + n2), uint32_t(tri->color));
      // Gr3Mesh reads the triangle again after a user lighting callback.
      if (!indices())
        continue;
    }
    res += GrFillTri0Cpp(dc, p + n0, p + n1, p + n2);
  }
  return res;
}

extern "C" int64_t Gr3MeshCpp(CDC *dc, int64_t vertex_cnt, CD3I32 *p,
                              int64_t tri_cnt, const CMeshTri *tri)
{
  if (!dc)
    dc = gr.dc;
  if (!p || !dc || vertex_cnt <= 0 ||
      uint64_t(vertex_cnt) > INT64_MAX / sizeof(CD3I32) ||
      (!tri && tri_cnt > 0))
    return 0;
  auto old_color = dc->color;
  size_t bytes = vertex_cnt * sizeof(CD3I32);
  auto *heap = CurrentTask()->data_heap;
  CD3I32 *pt = nullptr;
  if (dc->flags & DCF_TRANSFORMATION) {
    pt = reinterpret_cast<CD3I32 *>(MAlloc(bytes, heap));
    if (!pt)
      return 0;
    for (int64_t i = 0; i < vertex_cnt; i++) {
      CD3I64 v{p[i].x, p[i].y, p[i].z};
      DCTransformPoint(*dc, v);
      pt[i] = {int32_t(v.x), int32_t(v.y), int32_t(v.z)};
    }
    p = pt;
  }

  int64_t res = 0;
  if (dc->flags & DCF_SYMMETRY) {
    auto *pt_sym = reinterpret_cast<CD3I32 *>(MAlloc(bytes, heap));
    if (pt_sym) {
      for (int64_t i = 0; i < vertex_cnt; i++) {
        CD3I64 v{p[i].x, p[i].y, p[i].z};
        DCReflectCpp(dc, &v.x, &v.y, &v.z);
        pt_sym[i] = {int32_t(v.x), int32_t(v.y), int32_t(v.z)};
      }
      res = Gr3MeshPass(dc, vertex_cnt, pt_sym, tri_cnt, tri, true);
      Free(pt_sym);
    }
    if (dc->flags & DCF_JUST_MIRROR)
      goto mesh_done;
  }
  res += Gr3MeshPass(dc, vertex_cnt, p, tri_cnt, tri, false);
mesh_done:
  dc->color = old_color;
  Free(pt);
  return res;
}

extern "C" void DrawStdMsCpp(CDC *dc, int64_t x, int64_t y)
{
  dc->thick = 1;
  dc->flags &= ~(DCF_TRANSFORMATION | DCF_SYMMETRY);
  GrArrow3Cpp(dc, uint64_t(x) + 8, uint64_t(y) + 8, 0, x, y, 0);
}

extern "C" void DrawWaitMsCpp(CDC *dc, int64_t x, int64_t y)
{
  constexpr uint64_t tau = 0x401921FB54442D18;
  auto old_thick = dc->thick;
  auto old_color = dc->color;
  dc->thick = 3;
  dc->color = {{LTRED, ROPB_EQU}, {}};
  GrCircle3Cpp(dc, x, y, 0, 7, 1, 0, tau);
  GrLine3Cpp(dc, uint64_t(x) - 6, uint64_t(y) + 6, 0,
             uint64_t(x) + 6, uint64_t(y) - 6, 0, 1, 0);
  dc->color = {{RED, ROPB_EQU}, {}};
  GrCircleCpp(dc, x, y, 7, 1, 0, tau);
  GrLineCpp(dc, uint64_t(x) - 6, uint64_t(y) + 6,
            uint64_t(x) + 6, uint64_t(y) - 6, 1, 0);
  dc->thick = old_thick;
  dc->color = old_color;
}

extern "C" bool GRScrnCaptureReadCpp(const char *filename,CDC *dc,
                                     int64_t x,int64_t y)
{
  if (!dc)
    dc=gr.dc;
  CDC *dc2=GRReadCpp(filename,nullptr);
  if (dc2) {
    dc->color={};
    GrBlotCpp(dc,x,y,dc2);
    DCDelCpp(dc2);
    return true;
  }
  return false;
}

extern "C" int64_t GRScrnCaptureWriteCpp(const char *filename,
                                         uint8_t include_zoom)
{
  CDC *dc=DCScrnCaptureCpp(include_zoom,nullptr);
  if (!dc)
    return 0;
  int64_t size=GRWriteCpp(filename,dc,DCSF_COMPRESSED|DCSF_PALETTE_GET);
  DCDelCpp(dc);
  return size;
}
