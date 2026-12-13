#include "SpriteEd.hpp"
#include "GrGlbls.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../../Kernel/KernelB.hpp"

#include <bit>

extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask, CTask *task);
extern "C" void RegOneTimePopUpCpp(int64_t flag_num, const char *msg);

extern "C" void SpriteDCRst(CDC *dc);
extern "C" decltype(DCSymmetry3SetCpp) SpriteDCSymmetry3Set;

extern "C" CSprite *SpriteSetSettings(CDC *dc, CSprite *head, int64_t elem_num,
                                      int64_t x, int64_t y, uint32_t *_color,
                                      int64_t *_thick, int64_t *_xx, int64_t *_yy)
{
  auto *res = head->next;
  int64_t thick = 1, xx = 0, yy = 0;
  uint32_t color = BLACK;
  if (dc)
    SpriteDCRst(dc);
  for (; elem_num > 0 && res != head; --elem_num, res = res->next) {
    switch (res->type & SPG_TYPE_MASK) {
    case SPT_COLOR:
      color = res->c.color;
      if (dc)
        dc->color = std::bit_cast<CColorROPU32>(color);
      break;
    case SPT_DITHER_COLOR:
      color = ROPF_DITHER | uint8_t(res->d.dither_color) |
              (uint32_t(res->d.dither_color & 0xFF00) << 8);
      if (dc)
        dc->color = std::bit_cast<CColorROPU32>(color);
      break;
    case SPT_THICK:
      thick = res->t.thick;
      if (dc)
        dc->thick = thick;
      break;
    case SPT_SHIFT:
      xx += res->p.x1;
      yy += res->p.y1;
      break;
    case SPT_PLANAR_SYMMETRY:
      if (dc) {
        const uint64_t dx = uint64_t(x) + xx, dy = uint64_t(y) + yy;
        const int64_t x2 = dx + res->pp.x2, y2 = dy + res->pp.y2;
        if (SpriteDCSymmetry3Set(dc, dx + res->p.x1, dy + res->p.y1, 0,
                                 x2, y2, 0, x2, y2, 1))
          dc->flags |= DCF_SYMMETRY;
        else
          dc->flags &= ~DCF_SYMMETRY;
      }
      break;
    }
  }
  if (_color)
    *_color = color;
  if (_thick)
    *_thick = thick;
  if (_xx)
    *_xx = xx;
  if (_yy)
    *_yy = yy;
  return res;
}

extern "C" bool SpritePolyPtPlotCpp(CSprite *head, int64_t x, int64_t y, int64_t)
{
  const auto bytes = SpriteEditorImports()->SpriteElemQuedBaseSize(SPT_PT);
  if (bytes < int64_t(offsetof(CSprite, type) + sizeof(CSpritePt)))
    return false;
  auto *tmpg = reinterpret_cast<CSprite *>(CAlloc(bytes, CurrentTask()->data_heap));
  if (!tmpg)
    return false;
  tmpg->type = SPT_PT;
  tmpg->p.x1 = x;
  tmpg->p.y1 = y;
  QueIns(*tmpg, *head->last);
  return true;
}

void SpriteQueClear(CSprite *head)
{
  for (auto *elem = head->next; elem != head;) {
    auto *next = elem->next;
    Free(elem);
    elem = next;
  }
  head->next = head->last = head;
}

void SpriteQueDel(CSprite *head)
{
  SpriteQueClear(head);
  Free(head);
}

static CSprite *Sprite2SpriteQue(const uint8_t *elems, size_t available,
                                  const CSpriteEditorImports *kernel)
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
    if (!(elems[0] & SPG_TYPE_MASK))
      return head;
    const size_t size = kernel ? size_t(kernel->SpriteRecordStep(elems))
                               : SpriteElemSize(elems, available);
    if (!size || size > available || size > INT64_MAX - prefix)
      break;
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

CSprite *Sprite2SpriteQue(const uint8_t *elems, size_t available)
{
  // Document attachments have a byte bound and a fixed on-disk layout.
  return Sprite2SpriteQue(elems, available, nullptr);
}

extern "C" CSprite *Sprite2SpriteQueCpp(const uint8_t *elems)
{
  return Sprite2SpriteQue(elems, INT64_MAX, SpriteEditorImports());
}

static uint8_t *SpriteQue2Sprite(CSprite *head, int64_t *size, CHeapCtrl *heap)
{
  if (!head)
    return nullptr;
  const auto &kernel = *SpriteEditorImports();
  constexpr auto prefix = offsetof(CSprite, type);
  const auto end = kernel.SpriteElemQuedBaseSize(SPT_END);
  if (end <= int64_t(prefix))
    return nullptr;
  size_t bytes = end - prefix;
  for (auto *elem = head->next; elem != head; elem = elem->next) {
    const auto *data = reinterpret_cast<const uint8_t *>(elem) + prefix;
    const size_t extent = kernel.SpriteRecordStep(data);
    if (!extent || extent > INT64_MAX - bytes)
      return nullptr;
    bytes += extent;
  }
  if (size)
    *size = bytes;
  auto *result = MAlloc(bytes, heap);
  if (!result)
    return nullptr;
  auto *dst = result;
  for (auto *elem = head->next; elem != head; elem = elem->next) {
    const auto *data = reinterpret_cast<const uint8_t *>(elem) + prefix;
    const size_t extent = kernel.SpriteRecordStep(data);
    if (!extent || extent >= bytes - (dst - result)) {
      Free(result);
      return nullptr;
    }
    MemCpy(dst, data, extent);
    dst += extent;
  }
  *dst = SPT_END;
  return result;
}

extern "C" uint8_t *SpriteQue2SpriteCpp(CSprite *head, int64_t *size)
{
  return SpriteQue2Sprite(head, size, CurrentTask()->data_heap);
}

static bool SpriteEdUpdate(CDoc *doc, CDocEntry *doc_ce, CSprite *head)
{
  if (!doc || !doc_ce)
    return false;
  bool res = false;
  const bool unlock = DocLock(*doc);
  if (auto *bin = doc_ce->bin_data) {
    int64_t size;
    auto *data = SpriteQue2Sprite(head, &size, MemTaskHeap(doc->mem_task));
    if (data && uint64_t(size) <= UINT32_MAX) {
      Free(bin->data);
      bin->data = data;
      bin->size = size;
      res = true;
    } else {
      Free(data);
    }
  }
  if (unlock)
    DocUnlock(*doc);
  return res;
}

extern "C" void SpriteEdUpdateCpp(CDoc *doc, CDocEntry *doc_ce, CSprite *head)
{
  SpriteEdUpdate(doc, doc_ce, head);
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
    __builtin_memcpy(&x, ptr, sizeof(x));
    __builtin_memcpy(&y, ptr + sizeof(x), sizeof(y));
    x = SpriteCoordAdd(x, dx);
    y = SpriteCoordAdd(y, dy);
    __builtin_memcpy(ptr, &x, sizeof(x));
    __builtin_memcpy(ptr + sizeof(x), &y, sizeof(y));
    if (xyz) {
      int32_t z;
      __builtin_memcpy(&z, ptr + sizeof(x) + sizeof(y), sizeof(z));
      z = SpriteCoordAdd(z, dz);
      __builtin_memcpy(ptr + sizeof(x) + sizeof(y), &z, sizeof(z));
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

static constexpr uint64_t sprite_f64_sign = uint64_t{1} << 63;
static constexpr int64_t sprite_axis_scale = 0x10000;

static uint8_t *SpriteBody(CSprite *elem)
{
  return reinterpret_cast<uint8_t *>(elem) + offsetof(CSprite, type);
}

CSprite *SpriteElemAlloc(size_t size)
{
  return reinterpret_cast<CSprite *>(
      CAlloc(offsetof(CSprite, type) + size, CurrentTask()->data_heap));
}

static void SpriteR2P(CD3I64 p, uint64_t &mag, uint64_t &arg)
{
  const auto &kernel = *SpriteEditorImports();
  const auto x = F64FromI64(p.x), y = F64FromI64(p.y);
  arg = kernel.F64Arg(x, y);
  mag = kernel.F64Sqrt(kernel.F64Add(F64MulBits(x, x), F64MulBits(y, y)));
}

struct CSpriteTransformAxes
{
  int64_t width, height;
  uint64_t angle;
};

static CSpriteTransformAxes SpriteTransformAxes(const int64_t *r, int64_t width,
                                                int64_t height, uint64_t angle)
{
  const auto &kernel = *SpriteEditorImports();
  const auto c = kernel.F64Cos(angle ^ sprite_f64_sign);
  const auto s = kernel.F64Sin(angle ^ sprite_f64_sign);
  const auto xr = F64FromI64(width * sprite_axis_scale);
  const auto yr = F64FromI64(height * sprite_axis_scale);
  const auto x = Mat4x4MulXYZ(r, F64ToI64(F64MulBits(xr, c), 0x0C00),
                              F64ToI64(F64MulBits(xr, s), 0x0C00));
  const auto y = Mat4x4MulXYZ(
      r, F64ToI64(F64MulBits(yr, s ^ sprite_f64_sign), 0x0C00),
      F64ToI64(F64MulBits(yr, c), 0x0C00));
  uint64_t m1, arg1, m2, arg2;
  SpriteR2P(x, m1, arg1);
  SpriteR2P(y, m2, arg2);
  m2 = F64MulBits(m2,
                  kernel.F64Sin(kernel.F64Add(arg2, arg1 ^ sprite_f64_sign)) &
                      ~sprite_f64_sign);
  return {F64ToI64(m1, 0x0C00) / sprite_axis_scale,
          F64ToI64(m2, 0x0C00) / sprite_axis_scale, arg1 ^ sprite_f64_sign};
}

static CSprite *SpriteTransformAlloc(uint8_t type, size_t min_size,
                                     size_t extra = 0)
{
  const size_t size = SpriteEditorImports()->SpriteElemQuedBaseSize(type);
  if (size < offsetof(CSprite, type) + min_size || size > INT64_MAX - extra)
    return nullptr;
  return reinterpret_cast<CSprite *>(CAlloc(size + extra, CurrentTask()->data_heap));
}

extern "C" CSprite *SpriteTransformCircle(int64_t *r, CSprite *tmpg)
{
  auto *tmpg1 = SpriteTransformAlloc(SPT_ELLIPSE, sizeof(CSpritePtWHAng));
  if (!tmpg1)
    return nullptr;
  tmpg1->type = SPT_ELLIPSE | (tmpg->type & SPF_SEL);
  const auto center = Mat4x4MulXYZ(r, tmpg->p.x1, tmpg->p.y1);
  tmpg1->p.x1 = center.x;
  tmpg1->p.y1 = center.y;

  const auto radius = int64_t(tmpg->pr.radius) * sprite_axis_scale;
  uint64_t m1, arg1;
  SpriteR2P(Mat4x4MulXYZ(r, radius, 0), m1, arg1);
  const auto y = Mat4x4MulXYZ(r, 0, radius);
  const auto square = uint64_t(y.x) * y.x + uint64_t(y.y) * y.y;
  const auto m2 = SpriteEditorImports()->F64Sqrt(F64FromI64(int64_t(square)));
  tmpg1->pwha.pwh.width = F64ToI64(m1, 0x0C00) / sprite_axis_scale;
  tmpg1->pwha.pwh.height = F64ToI64(m2, 0x0C00) / sprite_axis_scale;
  const auto angle = arg1 ^ sprite_f64_sign;
  MemCpy(SpriteBody(tmpg1) + offsetof(CSpritePtWHAng, angle), &angle,
         sizeof(angle));
  return tmpg1;
}

extern "C" CSprite *SpriteTransformEllipse(int64_t *r, CSprite *tmpg)
{
  const bool polygon = (tmpg->type & SPG_TYPE_MASK) == SPT_POLYGON;
  auto *tmpg1 = SpriteTransformAlloc(tmpg->type, polygon ? sizeof(CSpritePtWHAngSides)
                                                        : sizeof(CSpritePtWHAng));
  if (!tmpg1)
    return nullptr;
  tmpg1->type = tmpg->type;
  if (polygon)
    tmpg1->pwhas.sides = tmpg->pwhas.sides;
  const auto center = Mat4x4MulXYZ(r, tmpg->p.x1, tmpg->p.y1);
  tmpg1->p.x1 = center.x;
  tmpg1->p.y1 = center.y;

  uint64_t angle;
  MemCpy(&angle, SpriteBody(tmpg) + offsetof(CSpritePtWHAng, angle),
         sizeof(angle));
  const auto axes = SpriteTransformAxes(r, tmpg->pwha.pwh.width,
                                        tmpg->pwha.pwh.height, angle);
  tmpg1->pwha.pwh.width = axes.width < 1 ? 1 : axes.width;
  tmpg1->pwha.pwh.height = axes.height < 1 ? 1 : axes.height;
  MemCpy(SpriteBody(tmpg1) + offsetof(CSpritePtWHAng, angle), &axes.angle,
         sizeof(angle));
  return tmpg1;
}

extern "C" CSprite *SpriteTransformRect(int64_t *r, CSprite *tmpg, uint64_t angle)
{
  auto *tmpg1 = SpriteTransformAlloc(SPT_ROTATED_RECT, sizeof(CSpritePtPtAng));
  if (!tmpg1)
    return nullptr;
  tmpg1->type = SPT_ROTATED_RECT | (tmpg->type & SPF_SEL);
  const auto corner = Mat4x4MulXYZ(r, tmpg->p.x1, tmpg->p.y1);
  tmpg1->p.x1 = corner.x;
  tmpg1->p.y1 = corner.y;
  const auto axes =
      SpriteTransformAxes(r, int64_t(tmpg->pp.x2) - tmpg->p.x1,
                          int64_t(tmpg->pp.y2) - tmpg->p.y1, angle);
  tmpg1->pp.x2 = SpriteCoordAdd(tmpg1->p.x1, axes.width < 1 ? 1 : axes.width);
  tmpg1->pp.y2 = SpriteCoordAdd(tmpg1->p.y1, axes.height < 1 ? 1 : axes.height);
  MemCpy(SpriteBody(tmpg1) + offsetof(CSpritePtPtAng, angle), &axes.angle,
         sizeof(angle));
  return tmpg1;
}

extern "C" CSprite *SpriteTransformBitMap(int64_t *r, CSprite *tmpg)
{
  const auto &kernel = *SpriteEditorImports();
  const auto width = tmpg->pwhu.pwh.width, height = tmpg->pwhu.pwh.height;
  const int64_t x = tmpg->p.x1, y = tmpg->p.y1;
  const auto p = Mat4x4MulXYZ(r, x, y);
  auto lo = p, hi = p;
  const CD3I64 corners[]{Mat4x4MulXYZ(r, x, y + height),
                         Mat4x4MulXYZ(r, x + width, y),
                         Mat4x4MulXYZ(r, x + width, y + height)};
  for (const auto q : corners) {
    if (q.x < lo.x)
      lo.x = q.x;
    if (q.y < lo.y)
      lo.y = q.y;
    if (q.z < lo.z)
      lo.z = q.z;
    if (q.x > hi.x)
      hi.x = q.x;
    if (q.y > hi.y)
      hi.y = q.y;
  }
  const auto w = uint64_t(hi.x) - lo.x, h = uint64_t(hi.y) - lo.y;
  if (w >= INT32_MAX - 7 || h >= INT32_MAX)
    return nullptr;
  auto *dc3 = kernel.DCNew(w + 1, h + 1, nullptr, false);
  if (!dc3)
    return nullptr;
  CDC img;
  MemSet(&img, 0, sizeof(img));
  img.width = width;
  img.width_internal = (int64_t(width) + 7) & ~7;
  img.height = height;
  img.body = SpriteBody(tmpg) + sizeof(CSpritePtWHU8s);
  img.dc_signature = DCS_SIGNATURE_VAL;

  dc3->color = std::bit_cast<CColorROPU32>(uint32_t(TRANSPARENT));
  kernel.GrRect(dc3, 0, 0, w + 1, h + 1);
  Free(dc3->r);
  kernel.DCMat4x4Set(dc3, r);
  dc3->flags |= DCF_TRANSFORMATION;
  dc3->x = uint64_t(x) - lo.x;
  dc3->y = uint64_t(y) - lo.y;
  dc3->z = uint64_t(0) - lo.z;
  kernel.GrBlot3(dc3, 0, 0, 0, &img);
  auto *elems = kernel.DC2Sprite(dc3);
  dc3->r = nullptr;
  kernel.DCDel(dc3);
  if (!elems)
    return nullptr;
  // The queued bitmap includes the END byte from DC2Sprite.
  const auto size = MSize(elems);
  auto *tmpg1 = size ? SpriteElemAlloc(size) : nullptr;
  if (tmpg1) {
    MemCpy(SpriteBody(tmpg1), elems, size);
    tmpg1->type = tmpg->type;
    tmpg1->p.x1 = p.x;
    tmpg1->p.y1 = p.y;
  }
  Free(elems);
  return tmpg1;
}

bool SpritePolyPtPlot(CDC *aux, int64_t x, int64_t y, int64_t z)
{
  return SpritePolyPtPlotCpp(reinterpret_cast<CSprite *>(aux->body), x, y, z);
}

static constexpr uint8_t default_polypt_map[]{0, 1, 2, 3, 0, 4, 5, 6, 7};
const uint8_t *polypt_map = default_polypt_map;

static uint8_t SpriteDirection(int32_t x, int32_t y, int32_t last_x,
                               int32_t last_y)
{
  const auto sign = [](int32_t a, int32_t b) { return (a > b) - (a < b); };
  return polypt_map[sign(x, last_x) + 1 + 3 * (sign(y, last_y) + 1)];
}

struct CSpritePolyPt
{
  int32_t x = 0, y = 0;
  uint32_t pending = 0;
  size_t num = 0, capacity = sizeof(buf);
  uint8_t buf[128], *data = buf;
};

[[gnu::noinline]] static bool SpritePathGrow(CSpritePolyPt &path)
{
  auto *data = MAlloc(path.capacity * 2, CurrentTask()->data_heap);
  if (!data)
    return false;
  MemCpy(data, path.data, path.capacity);
  if (path.data != path.buf)
    Free(path.data);
  path.data = data;
  path.capacity *= 2;
  return true;
}

[[gnu::always_inline]] static inline bool
SpriteTransformStep(CSpritePolyPt &path, int32_t xx, int32_t yy)
{
  // SpriteEd.HC stores I32 points, then drops consecutive duplicates
  // starting at (0,0). Pack each surviving step as Line produces it.
  if (xx == path.x && yy == path.y)
    return true;
  if (path.num == INT32_MAX)
    return false;
  const size_t bit = path.num * 3, i = bit >> 3;
  if (i >= path.capacity && !SpritePathGrow(path))
    return false;
  const auto shift = bit & 7;
  path.pending |= SpriteDirection(xx, yy, path.x, path.y) << shift;
  if (shift >= 5) {
    path.data[i] = path.pending;
    path.pending >>= 8;
  }
  path.x = xx;
  path.y = yy;
  ++path.num;
  return true;
}

static bool SpriteTransformPlot(CDC *aux, int64_t x, int64_t y, int64_t)
{
  return SpriteTransformStep(*reinterpret_cast<CSpritePolyPt *>(aux->body), x, y);
}

[[gnu::noinline]] static CSprite *SpriteTransformPolyPt(const int64_t *r,
                                                        CSprite *tmpg)
{
  const auto &kernel = *SpriteEditorImports();
  CSpritePolyPt path;
  CDC aux;
  aux.body = reinterpret_cast<uint8_t *>(&path);
  int64_t x1 = tmpg->npu.x, y1 = tmpg->npu.y;
  const auto start = Mat4x4MulXYZ(r, x1, y1);
  int64_t x3 = 0, y3 = 0;
  const auto *ptr = SpriteBody(tmpg) + sizeof(CSpriteNumPtU8s);
  const int64_t end = int64_t(tmpg->npu.num) * 3;
  for (int64_t i = 0; i < end; i += 3) {
    const unsigned shift = i & 7;
    unsigned bits = ptr[i >> 3] >> shift;
    if (shift > 5)
      bits |= unsigned(ptr[(i >> 3) + 1]) << (8 - shift);
    const auto j = bits & 7;
    x1 = uint64_t(x1) + gr_point_offsets.x[j];
    y1 = uint64_t(y1) + gr_point_offsets.y[j];
    const auto p = Mat4x4MulXYZ(r, x1, y1);
    const int64_t x = p.x - start.x, y = p.y - start.y;
    // The previous endpoint is already in the path. For a two-pixel
    // line the 32.32 step is exact and its high word floors the midpoint.
    const auto dx = AbsI64(x - x3), dy = AbsI64(y - y3);
    bool okay;
    if (dx <= 2 && dy <= 2) {
      okay = true;
      if (dx == 2 || dy == 2)
        okay = SpriteTransformStep(path, (x + x3) >> 1, (y + y3) >> 1);
      if (okay)
        okay = SpriteTransformStep(path, x, y);
    } else
      okay = kernel.Line(&aux, x3, y3, 0, x, y, 0, SpriteTransformPlot, 1, 0);
    if (!okay) {
      if (path.data != path.buf)
        Free(path.data);
      return nullptr;
    }
    x3 = x;
    y3 = y;
  }

  const auto whole = path.num * 3 >> 3;
  const auto bytes = (path.num * 3 + 7) >> 3;
  auto *tmpg3 =
      SpriteTransformAlloc(SPT_POLYPT, sizeof(CSpriteNumPtU8s), bytes);
  if (tmpg3) {
    tmpg3->npu.num = path.num;
    tmpg3->npu.x = start.x;
    tmpg3->npu.y = start.y;
    tmpg3->type = SPT_POLYPT | (tmpg->type & SPF_SEL);
    auto *dst = SpriteBody(tmpg3) + sizeof(CSpriteNumPtU8s);
    MemCpy(dst, path.data, whole);
    if (bytes > whole)
      dst[whole] = path.pending;
  }
  if (path.data != path.buf)
    Free(path.data);
  return tmpg3;
}

CSprite *SpritePolyPtEncode(CSprite *head, int32_t x, int32_t y)
{
  int32_t x3 = x, y3 = y;
  uint64_t num = 0;
  for (auto *tmpg1 = head->next; tmpg1 != head;) {
    auto *next = tmpg1->next;
    if (tmpg1->p.x1 == x3 && tmpg1->p.y1 == y3) {
      QueRem(*tmpg1);
      Free(tmpg1);
    } else {
      ++num;
      x3 = tmpg1->p.x1;
      y3 = tmpg1->p.y1;
    }
    tmpg1 = next;
  }

  auto *tmpg3 =
      num <= INT32_MAX
          ? SpriteElemAlloc(sizeof(CSpriteNumPtU8s) + ((num * 3 + 7) >> 3))
          : nullptr;
  if (tmpg3) {
    tmpg3->type = SPT_POLYPT;
    tmpg3->npu.num = num;
    tmpg3->npu.x = x;
    tmpg3->npu.y = y;
    auto *dst = SpriteBody(tmpg3) + sizeof(CSpriteNumPtU8s);
    x3 = x;
    y3 = y;
    uint64_t i = 0;
    for (auto *tmpg1 = head->next; tmpg1 != head; tmpg1 = tmpg1->next, i += 3) {
      const auto value = SpriteDirection(tmpg1->p.x1, tmpg1->p.y1, x3, y3);
      const unsigned shift = i & 7;
      dst[i >> 3] |= value << shift;
      if (shift > 5)
        dst[(i >> 3) + 1] |= value >> (8 - shift);
      x3 = tmpg1->p.x1;
      y3 = tmpg1->p.y1;
    }
  }
  SpriteQueClear(head);
  return tmpg3;
}

template <bool xyz>
static void SpriteTransformCoords(const int64_t *r, uint8_t *ptr, int64_t count)
{
  constexpr size_t stride = xyz ? sizeof(CD3I32) : sizeof(CD2I32);
  for (int64_t i = 0; i < count; ++i, ptr += stride) {
    CD3I32 p{};
    __builtin_memcpy(&p, ptr, stride);
    const auto q = Mat4x4MulXYZ(r, p.x, p.y, p.z);
    p = {int32_t(q.x), int32_t(q.y), int32_t(q.z)};
    __builtin_memcpy(ptr, &p, stride);
  }
}

extern "C" bool SpriteTransformQue(CSprite *head, int64_t *r)
{
  const auto &kernel = *SpriteEditorImports();
  for (auto *tmpg = head->next; tmpg != head; tmpg = tmpg->next) {
    if (!(tmpg->type & SPF_SEL))
      continue;
    auto *tmpg1 = tmpg;
    auto *body = SpriteBody(tmpg);
    switch (tmpg->type & SPG_TYPE_MASK) {
    case SPT_THICK: {
      const auto norm =
          kernel.F64Sqrt(F64FromI64(kernel.Mat4x4NormSqr65536(r)));
      tmpg->t.thick = F64ToI64(
          F64MulBits(F64FromI64(tmpg->t.thick),
                     kernel.F64Div(norm, F64FromI64(sprite_axis_scale))),
          0x0C00);
      if (tmpg->t.thick < 0)
        tmpg->t.thick = 0;
      break;
    }
    case SPT_PLANAR_SYMMETRY:
    case SPT_ARROW:
    case SPT_LINE:
      SpriteTransformCoords<false>(r, body + offsetof(CSpritePtPt, x2), 1);
      [[fallthrough]];
    case SPT_PT:
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT:
    case SPT_TEXT:
    case SPT_TEXT_BOX:
    case SPT_TEXT_DIAMOND:
      SpriteTransformCoords<false>(r, body + offsetof(CSpritePt, x1), 1);
      break;
    case SPT_BITMAP:
      tmpg1 = SpriteTransformBitMap(r, tmpg);
      break;
    case SPT_ROTATED_RECT: {
      uint64_t angle;
      MemCpy(&angle, body + offsetof(CSpritePtPtAng, angle), sizeof(angle));
      tmpg1 = SpriteTransformRect(r, tmpg, angle);
      break;
    }
    case SPT_RECT:
      tmpg1 = SpriteTransformRect(r, tmpg, 0);
      break;
    case SPT_CIRCLE:
      tmpg1 = SpriteTransformCircle(r, tmpg);
      break;
    case SPT_ELLIPSE:
    case SPT_POLYGON:
      tmpg1 = SpriteTransformEllipse(r, tmpg);
      break;
    case SPT_POLYLINE:
      SpriteTransformCoords<false>(r, body + sizeof(CSpriteNumU8s),
                                   tmpg->nu.num);
      break;
    case SPT_POLYPT:
      tmpg1 = SpriteTransformPolyPt(r, tmpg);
      break;
    case SPT_BSPLINE2:
    case SPT_BSPLINE3:
    case SPT_BSPLINE2_CLOSED:
    case SPT_BSPLINE3_CLOSED:
      SpriteTransformCoords<true>(r, body + sizeof(CSpriteNumU8s),
                                  tmpg->nu.num);
      break;
    case SPT_SHIFTABLE_MESH:
      SpriteTransformCoords<true>(r, body + offsetof(CSpritePtMeshU8s, x), 1);
      SpriteTransformCoords<true>(r, body + sizeof(CSpritePtMeshU8s),
                                  tmpg->pmu.vertex_cnt);
      break;
    case SPT_MESH:
      SpriteTransformCoords<true>(r, body + sizeof(CSpriteMeshU8s),
                                  tmpg->mu.vertex_cnt);
      break;
    }
    if (!tmpg1)
      return false;
    if (tmpg1 != tmpg) {
      QueIns(*tmpg1, *tmpg);
      QueRem(*tmpg);
      Free(tmpg);
      tmpg = tmpg1;
    }
  }
  return true;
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
  while (doc && SpriteEdTextPopUp(doc)) {
    auto *errors = DocNewCpp(nullptr, nullptr);
    if (!errors)
      break;
    task->put_doc = errors;
    DocPrintCpp(errors, "$WW,1$", 0, nullptr);
    int64_t size;
    elems = Code2Sprite(doc, &size);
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

extern "C" int64_t SpriteQueSelCnt(CSprite *head, uint8_t val = true)
{
  int64_t res = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next)
    if (bool(elem->type & SPF_SEL) == bool(val))
      ++res;
  return res;
}

extern "C" int64_t SpriteQueSelAll(CSprite *head, uint8_t val = true)
{
  int64_t res = 0;
  for (auto *elem = head->next; elem != head; elem = elem->next, ++res)
    elem->type = (elem->type & SPG_TYPE_MASK) | (val ? SPF_SEL : 0);
  return res;
}

extern "C" uint8_t *SpriteTransformCpp(const uint8_t *elems, int64_t *r)
{
  auto *head = r ? Sprite2SpriteQueCpp(elems) : nullptr;
  if (!head)
    return nullptr;
  SpriteQueSelAll(head);
  auto *result = SpriteTransformQue(head, r)
                     ? SpriteQue2SpriteCpp(head, nullptr)
                     : nullptr;
  SpriteQueDel(head);
  return result;
}

extern "C" int64_t PopUpSpriteEd(CSprite **_head, int64_t *_cur_elem_num)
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

constexpr int32_t SPEDT_SIMPLE_PT = 0, SPEDT_WIDTH_HEIGHT = 1, SPEDF_SEL = 1;

struct CEdSprite
{
  CEdSprite *next, *last;
  CSprite *g;
  int32_t type, num, flags, xx, yy, zz;
  int32_t *x, *y, *z, *w, *h;
};

static_assert(sizeof(CEdSprite) == 88 && offsetof(CEdSprite, g) == 16 &&
              offsetof(CEdSprite, type) == 24 && offsetof(CEdSprite, x) == 48 &&
              offsetof(CEdSprite, h) == 80);

// A packed sprite starts at CSprite.start. Its two queue links are virtual.
static uint8_t &SpriteCtrlType(CSprite *g)
{
  return *reinterpret_cast<uint8_t *>(uintptr_t(g) + offsetof(CSprite, type));
}

extern "C" CEdSprite *EdSpriteNew(int64_t type, CSprite *g)
{
  auto *res = reinterpret_cast<CEdSprite *>(
      CAlloc(sizeof(CEdSprite), CurrentTask()->data_heap));
  if (res) {
    res->g = g;
    if (SpriteCtrlType(g) & SPF_SEL)
      res->flags = SPEDF_SEL;
    res->type = type;
  }
  return res;
}

static int32_t SpriteCtrlPtRead(const int32_t *coord)
{
  int32_t v;
  __builtin_memcpy(&v, coord, sizeof(v));
  return v;
}

static bool SpritePtQueNew(uint8_t *elems, size_t size, int64_t x, int64_t y,
                           CEdSprite *head)
{
  head->next = head->last = head;
  const auto *kernel = size == INT64_MAX ? SpriteEditorImports() : nullptr;
  int64_t num = 0;
  for (; size; ++num) {
    const auto type = *elems & SPG_TYPE_MASK;
    if (type == SPT_END)
      return true;
    const size_t extent = kernel ? size_t(kernel->SpriteRecordStep(elems))
                                 : SpriteElemSize(elems, size);
    if (!extent || extent > size)
      return false;

    auto *tmpg = reinterpret_cast<CSprite *>(uintptr_t(elems) - offsetof(CSprite, type));
    const auto coord = [&](size_t offset) {
      return reinterpret_cast<int32_t *>(elems + offset);
    };
    const auto append = [&](size_t at, bool xyz = false, bool wh = false) {
      auto *pt = EdSpriteNew(wh ? SPEDT_WIDTH_HEIGHT : SPEDT_SIMPLE_PT, tmpg);
      if (!pt)
        return false;
      pt->num = num;
      pt->xx = x;
      pt->yy = y;
      pt->x = coord(at);
      pt->y = coord(at + sizeof(int32_t));
      if (xyz)
        pt->z = coord(at + 2 * sizeof(int32_t));
      if (wh) {
        pt->w = coord(offsetof(CSpritePtWH, width));
        pt->h = coord(offsetof(CSpritePtWH, height));
      }
      QueIns(*pt, *head->last);
      return true;
    };
    constexpr auto x1 = offsetof(CSpritePt, x1);
    switch (type) {
      case SPT_ELLIPSE:
      case SPT_POLYGON:
        if (!append(x1, false, true))
          return false;
        if (!append(x1))
          return false;
        break;
      case SPT_RECT:
      case SPT_ROTATED_RECT:
      case SPT_LINE:
      case SPT_ARROW:
      case SPT_PLANAR_SYMMETRY:
        if (!append(offsetof(CSpritePtPt, x2)))
          return false;
        [[fallthrough]];
      case SPT_TEXT:
      case SPT_TEXT_BOX:
      case SPT_TEXT_DIAMOND:
      case SPT_PT:
      case SPT_BITMAP:
      case SPT_FLOOD_FILL:
      case SPT_FLOOD_FILL_NOT:
      case SPT_CIRCLE:
        if (!append(x1))
          return false;
        break;
      case SPT_SHIFT:
        x = uint64_t(x) + SpriteCtrlPtRead(coord(x1));
        y = uint64_t(y) + SpriteCtrlPtRead(coord(offsetof(CSpritePt, y1)));
        break;
      case SPT_POLYLINE:
      case SPT_BSPLINE2:
      case SPT_BSPLINE3:
      case SPT_BSPLINE2_CLOSED:
      case SPT_BSPLINE3_CLOSED: {
        const auto n = SpriteCtrlPtRead(coord(offsetof(CSpriteNumU8s, num)));
        const bool xyz = type != SPT_POLYLINE;
        const size_t stride = xyz ? sizeof(CD3I32) : 2 * sizeof(int32_t);
        for (int32_t i = 0; i < n; ++i)
          if (!append(sizeof(CSpriteNumU8s) + i * stride, xyz))
            return false;
        break;
      }
      case SPT_POLYPT:
        if (!append(offsetof(CSpriteNumPtU8s, x)))
          return false;
        break;
      case SPT_SHIFTABLE_MESH:
        if (!append(offsetof(CSpritePtMeshU8s, x), true))
          return false;
        break;
    }
    elems += extent;
    size -= extent;
  }
  return false;
}

extern "C" void SpritePtQueNewCpp(uint8_t *elems, int64_t x, int64_t y, CEdSprite *head)
{
  SpritePtQueNew(elems, INT64_MAX, x, y, head);
}

static CD3I64 SpriteCtrlPtPos(const CEdSprite &pt)
{
  CD3I64 pos{int64_t(SpriteCtrlPtRead(pt.x)) + pt.xx,
             int64_t(SpriteCtrlPtRead(pt.y)) + pt.yy, 0};
  if (pt.type == SPEDT_WIDTH_HEIGHT) {
    pos.x += SpriteCtrlPtRead(pt.w);
    pos.y += SpriteCtrlPtRead(pt.h);
  }
  return pos;
}

static void SpriteCtrlPtSel(CEdSprite &pt, bool sel)
{
  pt.flags = (pt.flags & ~SPEDF_SEL) | (sel ? SPEDF_SEL : 0);
  auto &type = SpriteCtrlType(pt.g);
  type = (type & ~SPF_SEL) | (sel ? SPF_SEL : 0);
}

extern "C" void SpriteCtrlPtsDraw(CDC *dc, CEdSprite *head)
{
  const auto &kernel = *SpriteEditorImports();
  kernel.Refresh(1, false);
  kernel.DCFill(dc, TRANSPARENT);
  if (!kernel.Blink(std::bit_cast<uint64_t>(20.0)))
    return;
  for (auto *pt = head->next; pt != head; pt = pt->next) {
    const auto pos = SpriteCtrlPtPos(*pt);
    dc->color = std::bit_cast<CColorROPU32>(uint32_t(pt->flags & SPEDF_SEL ? RED : BLACK));
    kernel.GrRect(dc, pos.x - 2, pos.y - 2, 4, 4);
    dc->color = std::bit_cast<CColorROPU32>(uint32_t(WHITE));
    kernel.GrRect(dc, pos.x - 1, pos.y - 1, 2, 2);
  }
}

extern "C" void SpriteCtrlPtsMove(CEdSprite *head, int64_t dx, int64_t dy)
{
  const auto move = [](int32_t *coord, int64_t delta) {
    if (coord) [[likely]] {
      const auto v = SpriteCoordAdd(SpriteCtrlPtRead(coord), delta);
      __builtin_memcpy(coord, &v, sizeof(v));
    }
  };
  for (auto *pt = head->next; pt != head; pt = pt->next) {
    if (!(pt->flags & SPEDF_SEL))
      continue;
    if (pt->type == SPEDT_SIMPLE_PT) [[likely]] {
      move(pt->x, dx);
      move(pt->y, dy);
    } else if (pt->type == SPEDT_WIDTH_HEIGHT) {
      move(pt->w, dx);
      move(pt->h, dy);
    }
  }
}

static CEdSprite *SpriteCtrlPtNearest(CEdSprite *head, int64_t x, int64_t y)
{
  auto *best = head->next;
  int64_t best_dd = INT64_MAX;
  for (auto *pt = head->next; pt != head; pt = pt->next) {
    const auto pos = SpriteCtrlPtPos(*pt);
    const auto dx = uint64_t(pos.x) - x, dy = uint64_t(pos.y) - y;
    const auto dd = int64_t(dx * dx + dy * dy);
    if (dd < best_dd) {
      best_dd = dd;
      best = pt;
    }
  }
  return best;
}

static constexpr uint64_t sprite_ctrl_drag = (1ull << MSG_MS_MOVE) | (1ull << MSG_MS_L_UP);

static void SpriteCtrlPtsRect(CDC *dc, CEdSprite *head, int64_t xx, int64_t yy,
                              bool select)
{
  const auto &kernel = *SpriteEditorImports();
  int64_t xx2 = xx, yy2 = yy, x, y;
  for (;;) {
    SpriteCtrlPtsDraw(dc, head);
    dc->color = std::bit_cast<CColorROPU32>(ROPF_DITHER | (uint32_t(WHITE) << 16) | RED);
    kernel.GrBorder(dc, xx, yy, xx2, yy2, 1, 0);
    const auto msg = kernel.ScanMsg(&x, &y, sprite_ctrl_drag, nullptr);
    if (msg == MSG_MS_L_UP)
      break;
    if (msg == MSG_MS_MOVE) {
      xx2 = x;
      yy2 = y;
    }
  }
  if (xx2 < xx) {
    const auto swap = xx2;
    xx2 = xx;
    xx = swap;
  }
  if (yy2 < yy) {
    const auto swap = yy2;
    yy2 = yy;
    yy = swap;
  }
  for (auto *pt = head->next; pt != head; pt = pt->next) {
    const auto pos = SpriteCtrlPtPos(*pt);
    if (xx <= pos.x && pos.x <= xx2 && yy <= pos.y && pos.y <= yy2)
      SpriteCtrlPtSel(*pt, select);
  }
}

static bool SpriteCtrlPtsKey(int64_t ch, int64_t &mode, bool &res)
{
  switch (uint8_t(ch)) {
    case CH_SHIFT_ESC:
      res = false;
      [[fallthrough]];
    case CH_ESC:
      GetMsgCpp(nullptr, nullptr, 1ull << MSG_KEY_UP, nullptr);
      return true;
    case 'p':
    case 'P':
      mode &= ~1ll;
      break;
    case 'r':
    case 'R':
      mode |= 1;
      break;
  }
  return false;
}

static bool SpriteSelUnselShiftPts(uint8_t *elems, size_t size, int64_t x,
                                  int64_t y, int64_t *_cur_elem_num, int64_t mode)
{
  if (!elems)
    return false;
  const auto &kernel = *SpriteEditorImports();
  auto *dc = kernel.DCAlias(nullptr, nullptr);
  if (!dc)
    return false;
  CEdSprite head;
  bool res = SpritePtQueNew(elems, size, x, y, &head);
  int64_t cur_elem_num = 0;
  if (res && head.next != &head) {
    constexpr uint64_t select_msg =
        (1ull << MSG_KEY_DOWN) | (1ull << MSG_MS_R_UP) | (1ull << MSG_MS_L_DOWN);
    for (;;) {
      int64_t arg1, arg2;
      SpriteCtrlPtsDraw(dc, &head);
      const auto msg = kernel.ScanMsg(&arg1, &arg2, select_msg, nullptr);
      if (msg == MSG_MS_R_UP)
        break;
      if (msg == MSG_KEY_DOWN && SpriteCtrlPtsKey(arg1, mode, res))
        break;
      if (msg != MSG_MS_L_DOWN || mode < SPED_SEL || mode > SPED_SHIFT_RECTS)
        continue;

      int64_t xx = arg1, yy = arg2;
      if (mode & 1) {
        SpriteCtrlPtsRect(dc, &head, xx, yy, mode != SPED_UNSEL_RECTS);
        if (mode != SPED_SHIFT_RECTS)
          continue;
        int64_t next;
        do {
          SpriteCtrlPtsDraw(dc, &head);
          next = kernel.ScanMsg(&arg1, &arg2,
                                (1ull << MSG_KEY_DOWN) | (1ull << MSG_MS_L_DOWN),
                                nullptr);
        } while (!next);
        if (next == MSG_KEY_DOWN) {
          if (SpriteCtrlPtsKey(arg1, mode, res))
            break;
          continue;
        }
        xx = arg1;
        yy = arg2;
      } else {
        auto *pt = SpriteCtrlPtNearest(&head, xx, yy);
        cur_elem_num = pt->num;
        SpriteCtrlPtSel(*pt, mode != SPED_UNSEL);
        if (mode != SPED_SHIFT_PTS)
          continue;
      }

      int64_t next;
      do {
        SpriteCtrlPtsDraw(dc, &head);
        next = kernel.ScanMsg(&arg1, &arg2, sprite_ctrl_drag, nullptr);
        if (next) {
          SpriteCtrlPtsMove(&head, uint64_t(arg1) - xx, uint64_t(arg2) - yy);
          xx = arg1;
          yy = arg2;
        }
      } while (next != MSG_MS_L_UP);
      for (auto *pt = head.next; pt != &head; pt = pt->next)
        SpriteCtrlPtSel(*pt, false);
    }
  }
  for (auto *pt = head.next; pt != &head;) {
    auto *next = pt->next;
    Free(pt);
    pt = next;
  }
  kernel.DCFill(dc, TRANSPARENT);
  kernel.DCDel(dc);
  if (_cur_elem_num && res)
    *_cur_elem_num = cur_elem_num;
  return res;
}

extern "C" bool SpriteSelUnselShiftPtsCpp(uint8_t *elems, int64_t x, int64_t y,
                                          int64_t *_cur_elem_num, int64_t mode)
{
  return SpriteSelUnselShiftPts(elems, INT64_MAX, x, y, _cur_elem_num, mode);
}

static void SpriteEdCtrlPts(CDoc *doc, CDocEntry *doc_ce, int64_t x, int64_t y,
                             CSprite **_head, int64_t *_cur_elem_num,
                             int64_t mode, uint64_t old_de_flags)
{
  constexpr int64_t ARf_CSPRITE_PTS_RECTANGLES = 5;
  RegOneTimePopUpCpp(ARf_CSPRITE_PTS_RECTANGLES,
                    "You can switch between points\n"
                    "and rectangles with '$GREEN$p$FG$' and '$GREEN$r$FG$'.\n"
                    "Press '$GREEN$r$FG$' after one rectangle\n"
                    "to OR another rectangle.\n");
  doc_ce->base.de_flags = old_de_flags;

  const bool unlock = DocLock(*doc);
  auto *bin = doc_ce->bin_data;
  const auto size = bin ? bin->size : 0;
  auto *old_data = bin ? bin->data : nullptr;
  auto *data = old_data && size ? MAlloc(size, MemTaskHeap(doc->mem_task)) : nullptr;
  if (data) {
    MemCpy(data, old_data, size);
    bin->data = data;
  }
  if (unlock)
    DocUnlock(*doc);
  if (!data)
    return;

  int64_t cur_elem_num = *_cur_elem_num;
  CSprite *head = nullptr;
  if (SpriteSelUnselShiftPts(data, size, x, y, &cur_elem_num, mode))
    head = Sprite2SpriteQue(data, size);

  const bool unlock_done = DocLock(*doc);
  if (head) {
    SpriteQueDel(*_head);
    *_head = head;
    *_cur_elem_num = cur_elem_num;
    Free(old_data);
  } else {
    bin->data = old_data;
    Free(data);
  }
  if (unlock_done)
    DocUnlock(*doc);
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
  auto *insert_pt = SpriteSetSettings(nullptr, head, *_cur_elem_num);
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
    if (0 <= i && i < SPED_EXIT) {
      const auto *title = DefineSubCpp(i, "ST_SPRITE_ED_MENU");
      MemCpy(task->task_title, title, StrLen(title) + 1);
    }
    if (i == DOCM_CANCEL || i == SPED_EXIT || i == SPED_MAIN_MENU) {
      res = i == DOCM_CANCEL ? SPE_ABORT : i == SPED_EXIT ? SPE_EXIT : SPE_CONT;
      break;
    }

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
      case SPED_SEL:
      case SPED_SEL_RECTS:
      case SPED_UNSEL:
      case SPED_UNSEL_RECTS:
      case SPED_SHIFT_PTS:
      case SPED_SHIFT_RECTS:
        SpriteEdCtrlPts(doc, doc_ce, x, y, _head, _cur_elem_num, i, old_de_flags);
        break;
      case SPED_TRANSFORM_SEL: {
        if (!SpriteQueSelCnt(*_head))
          SpriteQueSelAll(*_head);
        int64_t r[16];
        if (SpriteEditorImports()->PopUpTransform(r) && SpriteTransformQue(*_head, r))
          SpriteEdUpdateCpp(doc, doc_ce, *_head);
        if (!SpriteQueSelCnt(*_head, false))
          SpriteQueSelAll(*_head, false);
        break;
      }
      case SPED_SHIFT_SUB_ORIGIN: {
        doc_ce->base.de_flags = old_de_flags;
        auto *insert_pt = SpriteSetSettings(nullptr, *_head, *_cur_elem_num);
        auto *tmpg = SpriteTransformAlloc(SPT_SHIFT, sizeof(CSpritePt));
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
