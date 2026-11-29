#include "../DolDoc/DolDoc.hpp"
#include "Gr.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"

static void SpritePolyPt(CDC &dc, uint64_t x, uint64_t y, uint64_t z,
                         const CSpriteNumPtU8s &elem, const uint8_t *points)
{
  constexpr int8_t gr_x_offsets[]{-1, 0, 1, -1, 1, -1, 0, 1},
      gr_y_offsets[]{-1, -1, -1, 0, 0, 1, 1, 1};
  x += elem.x;
  y += elem.y;
  GrPlot3Cpp(&dc, x, y, z);
  for (int64_t i = 0; i < int64_t(elem.num) * 3; i += 3) {
    uint16_t bits = points[i / 8];
    if (i % 8 > 5)
      bits |= uint16_t(points[i / 8 + 1]) << 8;
    auto j = (bits >> (i % 8)) & 7;
    x += gr_x_offsets[j];
    y += gr_y_offsets[j];
    GrPlot3Cpp(&dc, x, y, z);
  }
}

static void SpritePolyline(CDC &dc, uint64_t x, uint64_t y, uint64_t z,
                           const uint8_t *points, int32_t count)
{
  int32_t p[2], previous[2];
  if (count < 2)
    return;
  MemCpy(previous, points, sizeof(previous));
  for (int32_t i = 1; i < count; i++) {
    points += sizeof(p);
    MemCpy(p, points, sizeof(p));
    GrLine3Cpp(&dc, previous[0] + x, previous[1] + y, z, p[0] + x, p[1] + y, z,
               1, 0);
    MemCpy(previous, p, sizeof(p));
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
  MemCpy(&bits, angle, sizeof(bits));
  return bits;
}

bool Sprite3(CDC &dc, int64_t x0, int64_t y0, int64_t z0, const uint8_t *elems,
             size_t available, bool just_one_elem)
{
  constexpr uint32_t supported =
      (1u << SPT_END) | (1u << SPT_COLOR) | (1u << SPT_DITHER_COLOR) |
      (1u << SPT_THICK) | (1u << SPT_SHIFT) | (1u << SPT_PT) |
      (1u << SPT_POLYPT) | (1u << SPT_LINE) | (1u << SPT_POLYLINE) |
      (1u << SPT_RECT) | (1u << SPT_BITMAP) | (1u << SPT_TRANSFORM_ON) |
      (1u << SPT_TRANSFORM_OFF) | (1u << SPT_PLANAR_SYMMETRY) |
      (1u << SPT_ARROW) | (1u << SPT_FLOOD_FILL) | (1u << SPT_FLOOD_FILL_NOT) |
      (1u << SPT_MESH) | (1u << SPT_SHIFTABLE_MESH) | (1u << SPT_ROTATED_RECT) |
      (1u << SPT_CIRCLE) | (1u << SPT_ELLIPSE) | (1u << SPT_POLYGON) |
      (1u << SPT_BSPLINE2) | (1u << SPT_BSPLINE2_CLOSED) |
      (1u << SPT_BSPLINE3) | (1u << SPT_BSPLINE3_CLOSED);
  constexpr uint32_t flags_3d = DCF_TRANSFORMATION | DCF_SYMMETRY;
  constexpr uint64_t tau = 0x401921FB54442D18;
  if (!elems || !available)
    return false;
  uint32_t mask = 0;
  size_t size;
  if (just_one_elem) {
    size = SpriteElemSize(elems, available);
    if (size)
      mask = 1u << (*elems & SPG_TYPE_MASK);
  } else {
    size = SpriteSize(elems, available, &mask);
  }
  if (!size || (mask & ~supported))
    return false;
  uint64_t x = x0, y = y0, z = z0;
  auto old_color = dc.color;
  auto old_flags = dc.flags;
  auto old_sym = dc.sym;
  auto old_thick = dc.thick;
  if (dc.flags & DCF_LOCATE_NEAREST)
    dc.nearest_dist = INT64_MAX;
  for (size_t pos = 0; pos < size;) {
    auto *elem = elems + pos;
    auto type = *elem & SPG_TYPE_MASK;
    if (type == SPT_END)
      break;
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
      MemCpy(&t, elem, sizeof(t));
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
      MemCpy(&pp, elem, sizeof(pp));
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
      MemCpy(&pt, elem, sizeof(pt));
      if (type == SPT_SHIFT) {
        x += pt.x1;
        y += pt.y1;
      } else
        GrPlot3Cpp(&dc, pt.x1 + x, pt.y1 + y, z);
      break;
    }
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT: {
      CSpritePt pt;
      MemCpy(&pt, elem, sizeof(pt));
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
      MemCpy(&points, elem, sizeof(points));
      SpritePolyPt(dc, x, y, z, points, elem + sizeof(points));
      break;
    }
    case SPT_LINE:
    case SPT_ARROW:
    case SPT_RECT: {
      CSpritePtPt pp;
      MemCpy(&pp, elem, sizeof(pp));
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
      MemCpy(&pp, elem, sizeof(pp));
      int64_t x1 = x + pp.p.x1, y1 = y + pp.p.y1, z1 = z;
      auto *old_r = dc.r;
      Mat4x4MulXYZCpp(old_r, &x1, &y1, &z1);
      auto *r2 = Mat4x4IdentNewCpp(nullptr);
      if (!r2)
        break;
      uint64_t angle = SpriteAngle(elem + offsetof(CSpritePtPtAng, angle));
      Mat4x4RotZCpp(r2, angle ^ (1ULL << 63));
      Mat4x4TranslationEquCpp(r2, x1, y1, z1);
      auto *r = Mat4x4MulMat4x4NewCpp(old_r, r2, nullptr);
      if (r) {
        dc.flags |= DCF_TRANSFORMATION;
        DCMat4x4SetCpp(&dc, r);
        GrRect3Cpp(&dc, 0, 0, 0, int64_t(pp.x2) - pp.p.x1,
                   int64_t(pp.y2) - pp.p.y1);
        Free(dc.r);
        DCMat4x4SetCpp(&dc, old_r);
        dc.flags = (dc.flags & ~DCF_TRANSFORMATION) | old_flags;
      }
      Free(r2);
      break;
    }
    case SPT_CIRCLE: {
      CSpritePtRad pr;
      MemCpy(&pr, elem, sizeof(pr));
      GrCircle3Cpp(&dc, x + pr.p.x1, y + pr.p.y1, z, pr.radius, 1, 0, tau);
      break;
    }
    case SPT_ELLIPSE:
    case SPT_POLYGON: {
      CSpritePtWH pwh;
      MemCpy(&pwh, elem, sizeof(pwh));
      uint64_t angle = SpriteAngle(elem + offsetof(CSpritePtWHAng, angle));
      if (type == SPT_ELLIPSE)
        GrEllipse3Cpp(&dc, x + pwh.p.x1, y + pwh.p.y1, z, pwh.width, pwh.height,
                      angle, 1, 0, tau);
      else {
        int32_t sides;
        MemCpy(&sides, elem + offsetof(CSpritePtWHAngSides, sides), sizeof(sides));
        GrRegPoly3Cpp(&dc, x + pwh.p.x1, y + pwh.p.y1, z, pwh.width, pwh.height,
                      sides, angle, 1, 0, tau);
      }
      break;
    }
    case SPT_POLYLINE: {
      CSpriteNumU8s line;
      MemCpy(&line, elem, sizeof(line));
      SpritePolyline(dc, x, y, z, elem + sizeof(line), line.num);
      break;
    }
    case SPT_BSPLINE2:
    case SPT_BSPLINE2_CLOSED:
    case SPT_BSPLINE3:
    case SPT_BSPLINE3_CLOSED: {
      CSpriteNumU8s spline;
      MemCpy(&spline, elem, sizeof(spline));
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
      MemCpy(&pwh, elem, sizeof(pwh));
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
      MemCpy(&mesh, elem, sizeof(mesh));
      SpriteMesh(dc, elem + sizeof(mesh), mesh.vertex_cnt, mesh.tri_cnt, x, y,
                 z);
      break;
    }
    case SPT_SHIFTABLE_MESH: {
      CSpritePtMeshU8s mesh;
      MemCpy(&mesh, elem, sizeof(mesh));
      const uint8_t *data = elem + sizeof(mesh);
      if (dc.flags & DCF_TRANSFORMATION) {
        dc.x = int32_t(uint32_t(dc.x) + mesh.x);
        dc.y = int32_t(uint32_t(dc.y) + mesh.y);
        dc.z = int32_t(uint32_t(dc.z) + mesh.z);
        SpriteMesh(dc, data, mesh.vertex_cnt, mesh.tri_cnt, x, y, z);
        dc.x = int32_t(uint32_t(dc.x) - mesh.x);
        dc.y = int32_t(uint32_t(dc.y) - mesh.y);
        dc.z = int32_t(uint32_t(dc.z) - mesh.z);
      } else
        SpriteMesh(dc, data, mesh.vertex_cnt, mesh.tri_cnt, x + mesh.x,
                   y + mesh.y, z + mesh.z);
      break;
    }
    }
    pos += SpriteElemSize(elem, size - pos);
  }
  dc.sym = old_sym;
  dc.thick = old_thick;
  dc.color = old_color;
  dc.flags = (dc.flags & ~flags_3d) | (old_flags & flags_3d);
  return true;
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

extern "C" CDocEntryBase *DocSpriteCpp(CDoc *doc, const uint8_t *elems,
                                       const char *fmt)
{
  if (!doc)
    doc = DocPut();
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return nullptr;
  auto size = SpriteSize(elems, INT64_MAX);
  if (!size || size > UINT32_MAX)
    return nullptr;
  CDocLock lock(*doc);
  if (doc->cur_bin_num >= INT32_MAX)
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
  bin->num = doc->cur_bin_num++;
  const uint64_t arg = bin->num;
  auto *text = StrPrintJoin(nullptr, fmt ? fmt : "$SP,\"\",BI=%d$", 1, &arg);
  auto *base = text ? DocPutS(*doc, text, StrLen(text)) : nullptr;
  Free(text);
  auto *entry = reinterpret_cast<CDocEntry *>(base);
  if (!base || !(base->de_flags & DOCEF_HAS_BIN) || entry->bin_data ||
      uint32_t(entry->bin_num) != bin->num) {
    Free(bin->data);
    Free(bin);
    return nullptr;
  }
  MemCpy(bin->data, elems, size);
  bin->size = size;
  bin->use_cnt = 1;
  if (base->tag && *base->tag && (base->de_flags & DOCEF_TAG))
    bin->tag = StrNew(base->tag, heap);
  QueIns(*bin, *doc->bin_head.last);
  entry->bin_data = bin;
  return base;
}

extern "C" CDocEntryBase *SpriteCpp(const uint8_t *elems, const char *fmt)
{
  return DocSpriteCpp(nullptr, elems, fmt);
}
