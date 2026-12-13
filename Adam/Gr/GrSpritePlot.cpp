#include "../DolDoc/DolDoc.hpp"
#include "Gr.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"

static bool SpriteOverlap(const void *a, size_t n, const void *b, size_t m)
{
  auto x = uintptr_t(a), y = uintptr_t(b);
  return x <= y ? y - x < n : x - y < m;
}

template <class Plot>
static void SpriteThinPath(const uint8_t *points, int32_t count, uint64_t x,
                           uint64_t y, Plot plot)
{
  auto *dx = gr_point_offsets.x, *dy = gr_point_offsets.y;
  plot(x, y);
  // Eight successive BFieldExtU32 values occupy exactly three bytes.
  while (count > 0) {
    unsigned bits = *points++;
    if (count > 2)
      bits |= unsigned(*points++) << 8;
    if (count > 5)
      bits |= unsigned(*points++) << 16;
    const int n = count < 8 ? count : 8;
    for (int i = 0; i < n; i++) {
      x += dx[bits & 7];
      y += dy[bits & 7];
      bits >>= 3;
      plot(x, y);
    }
    count -= n;
  }
}

static void SpritePolyPt(CDC &dc, uint64_t x, uint64_t y, uint64_t z,
                         const CSpriteNumPtU8s &elem, const uint8_t *points)
{
  x += elem.x;
  y += elem.y;
  const auto count = elem.num;
  const auto path_size = (uint64_t(count) * 3 + 7) / 8;
  if (count >= 8 && GrThinOffscreen(dc) && dc.width > 0 && dc.height > 0 &&
      !SpriteOverlap(&dc, sizeof(dc), points, path_size)) {
    const uint64_t width = dc.width, height = dc.height;
    if ((dc.flags & (DCF_DONT_DRAW | DCF_RECORD_EXTENTS)) ==
        (DCF_DONT_DRAW | DCF_RECORD_EXTENTS)) {
      // SpriteExtents uses a null bitmap. GrPlot0 records only visible points.
      dc.db_z = z;
      SpriteThinPath(points, count, x, y, [&](uint64_t px, uint64_t py) {
        if (px < width && py < height)
          GrExtents(&dc, px, py, px, py);
      });
      return;
    }
    if (GrThinDirect(dc) && dc.width_internal >= dc.width) {
      auto *body = dc.body;
      const uint64_t stride = dc.width_internal, bytes = height * stride;
      // A write into the path can change the very next three-bit direction.
      if (!SpriteOverlap(body, bytes, points, path_size) &&
          !SpriteOverlap(body, bytes, &dc, sizeof(dc))) {
        dc.db_z = z;
        const auto color = dc.color.c0;
        SpriteThinPath(points, count, x, y, [&](uint64_t px, uint64_t py) {
          if (px < width && py < height)
            GrThinPixel(body[py * stride + px], color);
        });
        return;
      }
    }
  }
  GrPlot3Cpp(&dc, x, y, z);
  for (int64_t i = 0; i < int64_t(count) * 3; i += 3) {
    uint16_t bits = points[i / 8];
    if (i % 8 > 5)
      bits |= uint16_t(points[i / 8 + 1]) << 8;
    auto j = (bits >> (i % 8)) & 7;
    x += gr_point_offsets.x[j];
    y += gr_point_offsets.y[j];
    GrPlot3Cpp(&dc, x, y, z);
  }
}

static void SpritePolyline(CDC &dc, uint64_t x, uint64_t y, uint64_t z,
                           const uint8_t *elem, bool bounded)
{
  CSpriteNumU8s line;
  __builtin_memcpy(&line, elem, sizeof(line));
  const auto limit = bounded ? line.num : INT32_MAX;
  auto *points = elem + sizeof(line);
  CD2I32 p, previous;
  if (line.num < 2)
    return;
  __builtin_memcpy(&previous, points, sizeof(previous));
  for (int32_t i = 1; i < line.num && i < limit; i++) {
    points += sizeof(p);
    __builtin_memcpy(&p, points, sizeof(p));
    GrLine3Cpp(&dc, previous.x + x, previous.y + y, z, p.x + x, p.y + y, z, 1,
               0);
    previous = p;
    // GrLine3 callbacks can edit the count and the next pair of coordinates.
    __builtin_memcpy(&line, elem, sizeof(line));
  }
}

static CD3I32 *SpritePoints(const uint8_t *data, int64_t cnt, uint64_t x,
                           uint64_t y, uint64_t z)
{
  size_t bytes = cnt * sizeof(CD3I32);
  auto *p = reinterpret_cast<CD3I32 *>(MAlloc(bytes, CurrentTask()->data_heap));
  if (!p)
    return nullptr;
  MemCpy(p, data, bytes);
  if (x || y || z)
    for (int64_t i = 0; i < cnt; i++) {
      p[i].x = int32_t(p[i].x + x);
      p[i].y = int32_t(p[i].y + y);
      p[i].z = int32_t(p[i].z + z);
    }
  return p;
}

static void SpriteMesh(CDC &dc, const uint8_t *data, int64_t vertex_cnt,
                       int64_t tri_cnt, uint64_t x, uint64_t y, uint64_t z)
{
  auto *p = SpritePoints(data, vertex_cnt, x, y, z);
  if (!p)
    return;
  Gr3MeshCpp(&dc, vertex_cnt, p, tri_cnt,
             reinterpret_cast<const CMeshTri *>(data + vertex_cnt * sizeof(*p)));
  Free(p);
}

static uint64_t SpriteAngle(const uint8_t *angle)
{
  uint64_t bits;
  __builtin_memcpy(&bits, angle, sizeof(bits));
  return bits;
}

bool Sprite3(CDC &dc, int64_t x0, int64_t y0, int64_t z0, const uint8_t *elems,
             size_t available, bool just_one_elem)
{
  constexpr uint32_t flags_3d = DCF_TRANSFORMATION | DCF_SYMMETRY;
  constexpr uint64_t tau = 0x401921FB54442D18;
  if (!elems || !available)
    return false;
  // Validate a complete DolDoc attachment before changing its destination.
  // Sprite3 in HolyC has no length and reads the next record only after
  // drawing this one. A transform callback can change the stream.
  const bool bounded = available != INT64_MAX;
  if (bounded && !(just_one_elem ? SpriteElemSize(elems, available)
                                 : SpriteSize(elems, available)))
    return false;
  bool valid = true;
  uint64_t x = x0, y = y0, z = z0;
  auto old_color = dc.color;
  auto old_flags = dc.flags;
  auto old_sym = dc.sym;
  auto old_thick = dc.thick;
  if (dc.flags & DCF_LOCATE_NEAREST)
    dc.nearest_dist = INT64_MAX;
  for (auto *elem = elems;;) {
    auto type = *elem & SPG_TYPE_MASK;
    if (type == SPT_END)
      break;
    size_t step = 0;
    if (bounded && !(step = SpriteElemSize(elem, available))) {
      valid = false;
      break;
    }
    switch (type) {
    case SPT_COLOR:
      dc.color.c1.rop &= ~ROPBF_DITHER;
      dc.color.c1.color = 0;
      dc.color.c0.color = elem[1];
      break;
    case SPT_DITHER_COLOR:
      dc.color.c0.color = elem[1];
      dc.color.c1.color = elem[2];
      dc.color.c1.rop |= ROPBF_DITHER;
      break;
    case SPT_THICK: {
      CSpriteT t;
      __builtin_memcpy(&t, elem, sizeof(t));
      dc.thick = t.thick;
      DCThickScaleCpp(&dc);
      break;
    }
    case SPT_TRANSFORM_ON:
      if (!(dc.flags & DCF_TRANSFORMATION)) {
        x -= dc.x;
        y -= dc.y;
        z -= dc.z;
      }
      dc.flags |= DCF_TRANSFORMATION;
      break;
    case SPT_TRANSFORM_OFF:
      if (dc.flags & DCF_TRANSFORMATION) {
        x += dc.x;
        y += dc.y;
        z += dc.z;
      }
      dc.flags &= ~DCF_TRANSFORMATION;
      break;
    case SPT_PLANAR_SYMMETRY: {
      CSpritePtPt pp;
      __builtin_memcpy(&pp, elem, sizeof(pp));
      if (DCSymmetry3SetCpp(&dc, pp.p.x1 + x, pp.p.y1 + y, z, pp.x2 + x,
                            pp.y2 + y, z, pp.x2 + x, pp.y2 + y, z + 1))
        dc.flags |= DCF_SYMMETRY;
      else
        dc.flags &= ~DCF_SYMMETRY;
      break;
    }
    case SPT_SHIFT:
    case SPT_PT: {
      CSpritePt pt;
      __builtin_memcpy(&pt, elem, sizeof(pt));
      if (type == SPT_SHIFT) {
        x += pt.x1;
        y += pt.y1;
      } else
        GrPlot3Cpp(&dc, pt.x1 + x, pt.y1 + y, z);
      break;
    }
    case SPT_TEXT:
    case SPT_TEXT_BOX:
    case SPT_TEXT_DIAMOND: {
      CSpritePtStr ps;
      __builtin_memcpy(&ps, elem, sizeof(ps));
      const auto *s = reinterpret_cast<const char *>(elem + sizeof(ps));
      auto x1 = x + ps.p.x1, y1 = y + ps.p.y1;
      if (type == SPT_TEXT) {
        // GrPrint3 copies the string before the first glyph can overwrite it.
        uint64_t arg = reinterpret_cast<uintptr_t>(s);
        GrPrint3Cpp(&dc, x1, y1, z, "%s", 1, &arg);
      } else if (type == SPT_TEXT_BOX)
        GrTextBox3Cpp(&dc, x1, y1, z, s, 2);
      else
        GrTextDiamond3Cpp(&dc, x1, y1, z, s, 2);
      break;
    }
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT: {
      CSpritePt pt;
      __builtin_memcpy(&pt, elem, sizeof(pt));
      if (type == SPT_FLOOD_FILL) {
        GrFloodFill3Cpp(&dc, pt.x1 + x, pt.y1 + y, z, false);
      } else {
        auto color = dc.color;
        dc.color = {color.c0, {0, 0}};
        GrFloodFill3Cpp(&dc, pt.x1 + x, pt.y1 + y, z, true);
        dc.color = color;
      }
      break;
    }
    case SPT_POLYPT: {
      CSpriteNumPtU8s points;
      __builtin_memcpy(&points, elem, sizeof(points));
      SpritePolyPt(dc, x, y, z, points, elem + sizeof(points));
      break;
    }
    case SPT_LINE:
    case SPT_ARROW:
    case SPT_RECT: {
      CSpritePtPt pp;
      __builtin_memcpy(&pp, elem, sizeof(pp));
      if (type == SPT_LINE)
        GrLine3Cpp(&dc, pp.p.x1 + x, pp.p.y1 + y, z, pp.x2 + x, pp.y2 + y, z, 1,
                   0);
      else if (type == SPT_ARROW)
        GrArrow3Cpp(&dc, pp.p.x1 + x, pp.p.y1 + y, z, pp.x2 + x, pp.y2 + y, z);
      else
        GrRect3Cpp(&dc, pp.p.x1 + x, pp.p.y1 + y, z, int64_t(pp.x2) - pp.p.x1,
                   int64_t(pp.y2) - pp.p.y1);
      break;
    }
    case SPT_ROTATED_RECT: {
      CSpritePtPt pp;
      __builtin_memcpy(&pp, elem, sizeof(pp));
      int64_t x1 = x + pp.p.x1, y1 = y + pp.p.y1, z1 = z;
      auto *old_r = dc.r;
      Mat4x4MulXYZCpp(old_r, &x1, &y1, &z1);
      int64_t r2[16], r[16];
      Mat4x4IdentEquCpp(r2);
      uint64_t angle = SpriteAngle(elem + offsetof(CSpritePtPtAng, angle));
      Mat4x4RotZCpp(r2, angle ^ (1ULL << 63));
      Mat4x4TranslationEquCpp(r2, x1, y1, z1);
      dc.flags |= DCF_TRANSFORMATION;
      DCMat4x4SetCpp(&dc, Mat4x4MulMat4x4EquCpp(r, old_r, r2));
      GrRect3Cpp(&dc, 0, 0, 0, int64_t(pp.x2) - pp.p.x1,
                 int64_t(pp.y2) - pp.p.y1);
      DCMat4x4SetCpp(&dc, old_r);
      dc.flags = (dc.flags & ~DCF_TRANSFORMATION) | old_flags;
      break;
    }
    case SPT_CIRCLE: {
      CSpritePtRad pr;
      __builtin_memcpy(&pr, elem, sizeof(pr));
      GrCircle3Cpp(&dc, x + pr.p.x1, y + pr.p.y1, z, pr.radius, 1, 0, tau);
      break;
    }
    case SPT_ELLIPSE:
    case SPT_POLYGON: {
      CSpritePtWH pwh;
      __builtin_memcpy(&pwh, elem, sizeof(pwh));
      uint64_t angle = SpriteAngle(elem + offsetof(CSpritePtWHAng, angle));
      if (type == SPT_ELLIPSE)
        GrEllipse3Cpp(&dc, x + pwh.p.x1, y + pwh.p.y1, z, pwh.width, pwh.height,
                      angle, 1, 0, tau);
      else {
        int32_t sides;
        __builtin_memcpy(&sides, elem + offsetof(CSpritePtWHAngSides, sides),
                         sizeof(sides));
        GrRegPoly3Cpp(&dc, x + pwh.p.x1, y + pwh.p.y1, z, pwh.width, pwh.height,
                      sides, angle, 1, 0, tau);
      }
      break;
    }
    case SPT_POLYLINE:
      SpritePolyline(dc, x, y, z, elem, bounded);
      break;
    case SPT_BSPLINE2:
    case SPT_BSPLINE2_CLOSED:
    case SPT_BSPLINE3:
    case SPT_BSPLINE3_CLOSED: {
      CSpriteNumU8s spline;
      __builtin_memcpy(&spline, elem, sizeof(spline));
      auto *p = SpritePoints(elem + sizeof(spline), spline.num, x, y, z);
      if (!p)
        break;
      if (type == SPT_BSPLINE2 || type == SPT_BSPLINE2_CLOSED)
        Gr2BSpline3Cpp(&dc, p, spline.num, type == SPT_BSPLINE2_CLOSED);
      else
        Gr3BSpline3Cpp(&dc, p, spline.num, type == SPT_BSPLINE3_CLOSED);
      Free(p);
      break;
    }
    case SPT_BITMAP: {
      CSpritePtWH pwh;
      __builtin_memcpy(&pwh, elem, sizeof(pwh));
      CDC img;
      MemSet(&img, 0, sizeof(img));
      img.width = pwh.width;
      img.width_internal = (pwh.width + 7) & ~7;
      img.height = pwh.height;
      img.body = const_cast<uint8_t *>(elem + sizeof(pwh));
      img.dc_signature = DCS_SIGNATURE_VAL;
      GrBlot3Cpp(&dc, pwh.p.x1 + x, pwh.p.y1 + y, z, &img);
      break;
    }
    case SPT_MESH: {
      CSpriteMeshU8s mesh;
      __builtin_memcpy(&mesh, elem, sizeof(mesh));
      SpriteMesh(dc, elem + sizeof(mesh), mesh.vertex_cnt, mesh.tri_cnt, x, y,
                 z);
      break;
    }
    case SPT_SHIFTABLE_MESH: {
      CSpritePtMeshU8s mesh;
      __builtin_memcpy(&mesh, elem, sizeof(mesh));
      const uint8_t *data = elem + sizeof(mesh);
      auto x1 = x, y1 = y, z1 = z;
      if (dc.flags & DCF_TRANSFORMATION) {
        dc.x = int32_t(uint32_t(dc.x) + mesh.x);
        dc.y = int32_t(uint32_t(dc.y) + mesh.y);
        dc.z = int32_t(uint32_t(dc.z) + mesh.z);
      } else {
        x1 += mesh.x;
        y1 += mesh.y;
        z1 += mesh.z;
      }
      SpriteMesh(dc, data, mesh.vertex_cnt, mesh.tri_cnt, x1, y1, z1);
      if (dc.flags & DCF_TRANSFORMATION) {
        __builtin_memcpy(&mesh, elem, sizeof(mesh));
        dc.x = int32_t(uint32_t(dc.x) - mesh.x);
        dc.y = int32_t(uint32_t(dc.y) - mesh.y);
        dc.z = int32_t(uint32_t(dc.z) - mesh.z);
      }
      break;
    }
    }
    if (just_one_elem)
      break;
    if (bounded) {
      if (step >= available) {
        valid = false;
        break;
      }
      available -= step;
    } else {
      const auto bytes = SpriteRecordStep(elem);
      if (bytes <= 0) {
        valid = false;
        break;
      }
      step = bytes;
    }
    elem += step;
  }
  dc.sym = old_sym;
  dc.thick = old_thick;
  dc.color = old_color;
  dc.flags = (dc.flags & ~flags_3d) | (old_flags & flags_3d);
  return valid;
}

extern "C" void Sprite3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                           const uint8_t *elems, uint8_t just_one_elem)
{
  if (!dc)
    dc = gr.dc;
  if (dc)
    Sprite3(*dc, x, y, z, elems, INT64_MAX, just_one_elem);
}

extern "C" void Sprite3BCpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                            const uint8_t *elems)
{
  if (!dc)
    dc = gr.dc;
  if (!dc)
    return;
  auto old_x = dc->x, old_y = dc->y, old_z = dc->z;
  auto old_flags = dc->flags;
  dc->x = x;
  dc->y = y;
  dc->z = z;
  dc->flags |= DCF_TRANSFORMATION;
  Sprite3(*dc, 0, 0, 0, elems, INT64_MAX);
  dc->x = old_x;
  dc->y = old_y;
  dc->z = old_z;
  dc->flags =
      (dc->flags & ~DCF_TRANSFORMATION) | (old_flags & DCF_TRANSFORMATION);
}

extern "C" void Sprite3Mat4x4BCpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                                  const uint8_t *elems, const int64_t *m)
{
  if (!dc)
    dc = gr.dc;
  if (!dc || !m)
    return;
  int64_t r[16], new_m[16];
  auto *old_r = dc->r;
  auto old_flags = dc->flags & DCF_TRANSFORMATION;
  MemCpy(new_m, m, sizeof(new_m));
  dc->flags |= DCF_TRANSFORMATION;
  Mat4x4TranslationAddCpp(new_m, x, y, z);
  dc->r = Mat4x4MulMat4x4EquCpp(r, old_r, new_m);
  Sprite3(*dc, 0, 0, 0, elems, INT64_MAX);
  dc->r = old_r;
  dc->flags = (dc->flags & ~DCF_TRANSFORMATION) | old_flags;
}

extern "C" void Sprite3XBCpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              const uint8_t *elems, uint64_t angle)
{
  int64_t r[16];
  Mat4x4IdentEquCpp(r);
  Mat4x4RotXCpp(r, angle);
  Sprite3Mat4x4BCpp(dc, x, y, z, elems, r);
}

extern "C" void Sprite3YBCpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              const uint8_t *elems, uint64_t angle)
{
  int64_t r[16];
  Mat4x4IdentEquCpp(r);
  Mat4x4RotYCpp(r, angle);
  Sprite3Mat4x4BCpp(dc, x, y, z, elems, r);
}

extern "C" void Sprite3ZBCpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              const uint8_t *elems, uint64_t angle)
{
  int64_t r[16];
  Mat4x4IdentEquCpp(r);
  Mat4x4RotZCpp(r, angle);
  Sprite3Mat4x4BCpp(dc, x, y, z, elems, r);
}

extern "C" void SpriteExtentsCpp(const uint8_t *elems, int64_t *min_x,
                                  int64_t *max_x, int64_t *min_y,
                                  int64_t *max_y)
{
  constexpr int64_t origin = INT32_MAX / 2;
  auto *dc = DCNewCpp(INT32_MAX, INT32_MAX, nullptr, true);
  int64_t x1 = INT64_MAX, x2 = INT64_MIN, y1 = INT64_MAX, y2 = INT64_MIN;
  if (dc) {
    DCExtentsInitCpp(dc);
    Sprite3(*dc, origin, origin, origin, elems, INT64_MAX);
    x1 = dc->min_x;
    x2 = dc->max_x;
    y1 = dc->min_y;
    y2 = dc->max_y;
    if (x1 <= x2) {
      x1 -= origin;
      x2 -= origin;
    }
    if (y1 <= y2) {
      y1 -= origin;
      y2 -= origin;
    }
  }
  if (min_x)
    *min_x = x1;
  if (max_x)
    *max_x = x2;
  if (min_y)
    *min_y = y1;
  if (max_y)
    *max_y = y2;
  DCDelCpp(dc);
}

extern "C" CDC *Sprite2DCCpp(const uint8_t *elems)
{
  int64_t min_x, max_x, min_y, max_y;
  SpriteExtentsCpp(elems, &min_x, &max_x, &min_y, &max_y);
  auto *res = DCNewCpp(uint64_t(max_x) - min_x + 1,
                      uint64_t(max_y) - min_y + 1, nullptr, false);
  if (res)
    Sprite3(*res, 0 - uint64_t(min_x), 0 - uint64_t(min_y), 0, elems, INT64_MAX);
  return res;
}

extern "C" uint64_t SpriteAngleBlend(const uint8_t *a, const uint8_t *b,
                                     int64_t t0, int64_t t1);

extern "C" uint8_t *SpriteInterpolateCpp(uint64_t t, const uint8_t *elems0,
                                         const uint8_t *elems1)
{
  constexpr uint64_t GRAPHICS_EXCEPTION = 0x7363696870617247;
  if (!elems0 || !elems1)
    RaiseHolyC(GRAPHICS_EXCEPTION);
  const auto scale = F64FromI64(GR_SCALE);
  int64_t t1 = F64ToI64(F64MulBits(scale, t), 0x0C00);
  int64_t t0 = uint64_t(GR_SCALE) - t1;
  const bool first = F64CompareBits(t, 0x3FE0000000000000) < 0;
  const auto *src = first ? elems0 : elems1;
  const auto size = SpriteSizeCpp(src);
  if (size <= 0)
    RaiseHolyC(GRAPHICS_EXCEPTION);
  auto *res = MAlloc(size, CurrentTask()->data_heap);
  if (!res)
    return nullptr;
  MemCpy(res, src, size);

  const auto *p0 = elems0, *p1 = elems1;
  auto *p = res;
  auto fail = [&] {
    Free(res);
    RaiseHolyC(GRAPHICS_EXCEPTION);
  };
  auto blend = [&](size_t offset, size_t count) {
    for (size_t i = 0; i < count; i++, offset += sizeof(int32_t)) {
      int32_t a, b;
      __builtin_memcpy(&a, p0 + offset, sizeof(a));
      __builtin_memcpy(&b, p1 + offset, sizeof(b));
      int64_t scaled = uint64_t(a) * t0 + uint64_t(b) * t1;
      int32_t value = scaled >> 32;
      __builtin_memcpy(p + offset, &value, sizeof(value));
    }
  };
  while (*p0 & SPG_TYPE_MASK) {
    auto type = *p0 & SPG_TYPE_MASK;
    if (type != (*p1 & SPG_TYPE_MASK))
      fail();
    const auto step0 = SpriteRecordStep(p0), step1 = SpriteRecordStep(p1);
    if (step0 <= 0 || step1 <= 0)
      fail();
    constexpr size_t pt = offsetof(CSpritePt, x1);
    switch (type) {
    case SPT_ROTATED_RECT: {
      constexpr size_t offset = offsetof(CSpritePtPtAng, angle);
      auto angle = SpriteAngleBlend(p0 + offset, p1 + offset, t0, t1);
      __builtin_memcpy(p + offset, &angle, sizeof(angle));
      [[fallthrough]];
    }
    case SPT_RECT:
    case SPT_LINE:
    case SPT_ARROW:
    case SPT_PLANAR_SYMMETRY:
      blend(pt, 4);
      break;
    case SPT_TEXT:
    case SPT_TEXT_BOX:
    case SPT_TEXT_DIAMOND:
    case SPT_PT:
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT:
    case SPT_SHIFT:
    case SPT_BITMAP:
      blend(pt, 2);
      break;
    case SPT_CIRCLE:
      blend(pt, 3);
      break;
    case SPT_ELLIPSE:
    case SPT_POLYGON:
      blend(pt, 4);
      break;
    case SPT_POLYPT:
      blend(offsetof(CSpriteNumPtU8s, x), 2);
      break;
    case SPT_POLYLINE:
    case SPT_BSPLINE2:
    case SPT_BSPLINE3:
    case SPT_BSPLINE2_CLOSED:
    case SPT_BSPLINE3_CLOSED:
    case SPT_MESH:
    case SPT_SHIFTABLE_MESH: {
      size_t base = sizeof(CSpriteNumU8s);
      size_t offset = offsetof(CSpriteNumU8s, num);
      if (type == SPT_MESH) {
        base = sizeof(CSpriteMeshU8s);
        offset = offsetof(CSpriteMeshU8s, vertex_cnt);
      } else if (type == SPT_SHIFTABLE_MESH) {
        base = sizeof(CSpritePtMeshU8s);
        offset = offsetof(CSpritePtMeshU8s, vertex_cnt);
      }
      int32_t a, b;
      __builtin_memcpy(&a, p0 + offset, sizeof(a));
      __builtin_memcpy(&b, p1 + offset, sizeof(b));
      if (a < 0 || a != b)
        fail();
      blend(base, size_t(a) * (type == SPT_POLYLINE ? 2 : 3));
      break;
    }
    }
    p0 += step0;
    p1 += step1;
    p += first ? step0 : step1;
  }
  return res;
}

extern "C" CDocEntryBase *DocSpriteCpp(CDoc *doc, const uint8_t *elems,
                                       const char *fmt)
{
  if (!doc)
    doc = DocPut();
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return nullptr;
  CDocLock lock(*doc);
  const auto size = SpriteSizeCpp(elems);
  if (size <= 0 || size > UINT32_MAX)
    return nullptr;
  auto *heap = MemTaskHeap(doc->mem_task);
  auto *bin = reinterpret_cast<CDocBin *>(CAlloc(sizeof(CDocBin), heap));
  if (!bin)
    return nullptr;
  bin->data = MAlloc(size, heap);
  if (!bin->data) {
    Free(bin);
    return nullptr;
  }
  bin->size = size;
  MemCpy(bin->data, elems, size);
  bin->num = doc->cur_bin_num++;
  bin->use_cnt = 1;
  QueIns(*bin, *doc->bin_head.last);
  const uint64_t arg = bin->num;
  auto *text = StrPrintJoin(nullptr, fmt ? fmt : "$SP,\"\",BI=%d$", 1, &arg);
  auto *base = text ? DocPutS(*doc, text, StrLen(text)) : nullptr;
  Free(text);
  auto *entry = reinterpret_cast<CDocEntry *>(base);
  if (!base || !(base->de_flags & DOCEF_HAS_BIN) || entry->bin_data ||
      uint32_t(entry->bin_num) != bin->num) {
    QueRem(*bin);
    Free(bin->data);
    Free(bin);
    return nullptr;
  }
  entry->bin_data = bin;
  if (base->tag && *base->tag && (base->de_flags & DOCEF_TAG))
    bin->tag = StrNew(base->tag, heap);
  return base;
}

extern "C" CDocEntryBase *SpriteCpp(const uint8_t *elems, const char *fmt)
{
  return DocSpriteCpp(nullptr, elems, fmt);
}
