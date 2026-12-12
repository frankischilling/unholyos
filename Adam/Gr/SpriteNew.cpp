#include "../../Kernel/KernelB.hpp"
#include "Gr.hpp"
#include <initializer_list>

int64_t sprite_elem_base_sizes[SPT_TYPES_NUM]{
    sizeof(CSpriteBase),         // SPT_END
    sizeof(CSpriteColor),        // SPT_COLOR
    sizeof(CSpriteDitherColor),  // SPT_DITHER_COLOR
    sizeof(CSpriteT),            // SPT_THICK
    sizeof(CSpritePtPt),         // SPT_PLANAR_SYMMETRY
    sizeof(CSpriteBase),         // SPT_TRANSFORM_ON
    sizeof(CSpriteBase),         // SPT_TRANSFORM_OFF
    sizeof(CSpritePt),           // SPT_SHIFT
    sizeof(CSpritePt),           // SPT_PT
    sizeof(CSpriteNumPtU8s),     // SPT_POLYPT
    sizeof(CSpritePtPt),         // SPT_LINE
    sizeof(CSpriteNumU8s),       // SPT_POLYLINE
    sizeof(CSpritePtPt),         // SPT_RECT
    sizeof(CSpritePtPtAng),      // SPT_ROTATED_RECT
    sizeof(CSpritePtRad),        // SPT_CIRCLE
    sizeof(CSpritePtWHAng),      // SPT_ELLIPSE
    sizeof(CSpritePtWHAngSides), // SPT_POLYGON
    sizeof(CSpriteNumU8s),       // SPT_BSPLINE2
    sizeof(CSpriteNumU8s),       // SPT_BSPLINE2_CLOSED
    sizeof(CSpriteNumU8s),       // SPT_BSPLINE3
    sizeof(CSpriteNumU8s),       // SPT_BSPLINE3_CLOSED
    sizeof(CSpritePt),           // SPT_FLOOD_FILL
    sizeof(CSpritePt),           // SPT_FLOOD_FILL_NOT
    sizeof(CSpritePtWHU8s),      // SPT_BITMAP
    sizeof(CSpriteMeshU8s),      // SPT_MESH
    sizeof(CSpritePtMeshU8s),    // SPT_SHIFTABLE_MESH
    sizeof(CSpritePtPt),         // SPT_ARROW
    sizeof(CSpritePtStr),        // SPT_TEXT
    sizeof(CSpritePtStr),        // SPT_TEXT_BOX
    sizeof(CSpritePtStr),        // SPT_TEXT_DIAMOND
};

const int64_t *sprite_source_sizes;

static const int64_t *SpriteSizes()
{
  const auto *sizes = __atomic_load_n(&sprite_source_sizes, __ATOMIC_ACQUIRE);
  return sizes ? sizes : sprite_elem_base_sizes;
}

extern "C" int64_t SpriteElemQuedBaseSize(int64_t type)
{
  type &= SPG_TYPE_MASK;
  return type < SPT_TYPES_NUM
             ? uint64_t(SpriteSizes()[type]) + offsetof(CSprite, type)
             : 0;
}

static const uint8_t *SpriteElem(const CSprite *tmpg)
{
  return reinterpret_cast<const uint8_t *>(reinterpret_cast<uintptr_t>(tmpg) +
                                           offsetof(CSprite, type));
}

// A document supplies the attachment size. HolyC's SpriteElemSize only
// receives the record and computes a signed length from the live table.
template <bool Bounded>
static int64_t SpriteElemBytes(const uint8_t *elem, size_t available,
                               const int64_t *sizes, unsigned type)
{
  if (type >= SPT_TYPES_NUM)
    return 0;
  const uint64_t base = sizes[type];
  uint64_t extra = 0;
  if (Bounded && base > available)
    return 0;
  auto number = [elem](size_t offset) {
    int32_t res;
    __builtin_memcpy(&res, elem + offset, sizeof(res));
    return int64_t(res);
  };
  switch (type) {
  case SPT_POLYLINE:
  case SPT_POLYPT:
  case SPT_BSPLINE2:
  case SPT_BSPLINE2_CLOSED:
  case SPT_BSPLINE3:
  case SPT_BSPLINE3_CLOSED: {
    auto count = number(1);
    if (Bounded && count < 0)
      return 0;
    extra = type == SPT_POLYPT     ? (count * 3 + 7) >> 3
            : type == SPT_POLYLINE ? count * sizeof(CD2I32)
                                   : count * sizeof(CD3I32);
    break;
  }
  case SPT_TEXT:
  case SPT_TEXT_BOX:
  case SPT_TEXT_DIAMOND:
    while (!Bounded || extra < available - base)
      if (!elem[sizeof(CSpritePtStr) + extra++])
        return base + extra;
    return 0;
  case SPT_BITMAP: {
    int64_t w = number(offsetof(CSpritePtWH, width)),
            h = number(offsetof(CSpritePtWH, height));
    if (Bounded && (w < 0 || h < 0 || w > INT32_MAX - 7))
      return 0;
    extra = ((w + 7) & ~7) * h;
    break;
  }
  case SPT_MESH:
  case SPT_SHIFTABLE_MESH: {
    size_t offset = type == SPT_MESH ? offsetof(CSpriteMeshU8s, vertex_cnt)
                                     : offsetof(CSpritePtMeshU8s, vertex_cnt);
    auto vertices = number(offset), triangles = number(offset + 4);
    if (Bounded && (vertices < 0 || triangles < 0))
      return 0;
    extra = vertices * sizeof(CD3I32) + triangles * sizeof(CMeshTri);
    break;
  }
  }
  return !Bounded || extra <= available - base ? base + extra : 0;
}

size_t SpriteElemSize(const uint8_t *elem, size_t available)
{
  if (!elem || !available)
    return 0;
  return SpriteElemBytes<true>(elem, available, sprite_elem_base_sizes,
                               *elem & SPG_TYPE_MASK);
}

[[gnu::always_inline]] static inline int64_t
SpriteStep(const uint8_t *elem, const int64_t *sizes, unsigned type)
{
  // The drawing settings, shifts and points before SPT_POLYPT have no
  // payload. Their entire length comes from the table in SpriteNew.HC.
  if (type < SPT_POLYPT)
    return sizes[type];
  return SpriteElemBytes<false>(elem, 0, sizes, type);
}

int64_t SpriteRecordStep(const uint8_t *elem)
{
  return SpriteStep(elem, SpriteSizes(), *elem & SPG_TYPE_MASK);
}

extern "C" int64_t SpriteElemSizeCpp(const CSprite *tmpg)
{
  return tmpg ? SpriteRecordStep(SpriteElem(tmpg)) : 0;
}

size_t SpriteSize(const uint8_t *elems, size_t available)
{
  for (size_t pos = 0; elems && pos < available;) {
    auto type = elems[pos] & SPG_TYPE_MASK;
    auto size = SpriteElemSize(elems + pos, available - pos);
    if (!size)
      return 0;
    pos += size;
    if (type == SPT_END)
      return pos;
  }
  return 0;
}

extern "C" int64_t SpriteSizeCpp(const uint8_t *elems)
{
  if (!elems)
    return 0;
  const auto *sizes = SpriteSizes();
  const auto *p = elems;
  while (auto type = *p & SPG_TYPE_MASK) {
    const auto step = SpriteStep(p, sizes, type);
    if (step <= 0)
      return 0;
    p += step;
  }
  return uint64_t(p - elems) + sizes[SPT_END];
}

int64_t SpriteTypeMask(const uint8_t *elems, size_t available)
{
  int64_t res = 0;
  for (size_t pos = 0; elems && pos < available;) {
    auto type = elems[pos] & SPG_TYPE_MASK;
    if (type == SPT_END)
      return res;
    auto size = SpriteElemSize(elems + pos, available - pos);
    if (!size)
      break;
    res |= int64_t{1} << type;
    pos += size;
  }
  return int64_t{1} << SPT_TYPES_NUM;
}

extern "C" int64_t SpriteTypeMaskCpp(const uint8_t *elems)
{
  constexpr int64_t invalid = int64_t{1} << SPT_TYPES_NUM;
  if (!elems)
    return invalid;
  const auto *sizes = SpriteSizes();
  int64_t res = 0;
  while (auto type = *elems & SPG_TYPE_MASK) {
    const auto step = SpriteStep(elems, sizes, type);
    if (step <= 0)
      return invalid;
    res |= int64_t{1} << type;
    elems += step;
  }
  return res;
}

extern "C" void SpriteSelAllCpp(uint8_t *elems, uint8_t val)
{
  const auto *sizes = SpriteSizes();
  while (elems && (*elems & SPG_TYPE_MASK)) {
    const auto type = *elems & SPG_TYPE_MASK;
    *elems = type | (val ? SPF_SEL : 0);
    const auto step = SpriteStep(elems, sizes, type);
    if (step <= 0)
      return;
    elems += step;
  }
}

extern "C" uint8_t *DC2SpriteCpp(CDC *tmpb)
{
  if (!tmpb || !tmpb->body || tmpb->width < 0 || tmpb->height < 0 ||
      tmpb->width_internal < tmpb->width)
    return nullptr;
  size_t size = uint64_t(tmpb->width_internal) * tmpb->height;
  const auto *sizes = SpriteSizes();
  const uint64_t extra = uint64_t(sizes[SPT_BITMAP]) + sizes[SPT_END];
  if (extra < sizeof(CSpritePtWH) + sizeof(CSpriteBase) ||
      extra > INT64_MAX - size)
    return nullptr;
  auto *elems = CAllocCpp(extra + size, nullptr);
  if (elems) {
    CSpritePtWH tmpg{{SPT_BITMAP, 0, 0}, tmpb->width, tmpb->height};
    MemCpy(elems, &tmpg, sizeof(tmpg));
    MemCpy(elems + sizeof(tmpg), tmpb->body, size);
  }
  return elems;
}

extern "C" char *SpriteElem2SummaryCpp(const CSprite *tmpg)
{
  if (!tmpg)
    return nullptr;
  auto *elem = SpriteElem(tmpg);
  auto type = *elem & SPG_TYPE_MASK;
  char buf[144], buf2[144];
  StrCpyCpp(buf, DefineSubCpp(type, "ST_SPRITE_ELEM_TYPES"));
  auto cat = [&](const char *fmt, std::initializer_list<uint64_t> args) {
    CatPrintCpp(buf, fmt, args.size(), args.begin());
  };
  auto n = [elem](size_t offset) -> uint64_t {
    int32_t value;
    __builtin_memcpy(&value, elem + offset, sizeof(value));
    return int64_t(value);
  };
  switch (type) {
  case SPT_COLOR:
    cat(" %s", {reinterpret_cast<uintptr_t>(Color2StrCpp(buf2, elem[1]))});
    break;
  case SPT_DITHER_COLOR: {
    uint32_t c = ROPF_DITHER | elem[1] | (uint32_t(elem[2]) << 16);
    cat(" %s", {reinterpret_cast<uintptr_t>(Color2StrCpp(buf2, c))});
    break;
  }
  case SPT_PT:
  case SPT_FLOOD_FILL:
  case SPT_FLOOD_FILL_NOT:
  case SPT_SHIFT:
    cat(" (%d,%d)", {n(1), n(5)});
    break;
  case SPT_LINE:
  case SPT_ARROW:
  case SPT_PLANAR_SYMMETRY:
  case SPT_RECT:
  case SPT_ROTATED_RECT:
    cat(" (%d,%d),(%d,%d)", {n(1), n(5), n(9), n(13)});
    break;
  case SPT_CIRCLE:
    cat(" (%d,%d):%dR", {n(1), n(5), n(9)});
    break;
  case SPT_THICK:
    cat(" %d", {n(1)});
    break;
  case SPT_TEXT:
  case SPT_TEXT_BOX:
  case SPT_TEXT_DIAMOND:
    cat(" %d,%d:%-16t$$Q", {n(1), n(5), reinterpret_cast<uintptr_t>(elem + 9)});
    break;
  case SPT_POLYLINE:
  case SPT_POLYPT:
    cat(" %d (%d,%d)", {n(1), n(5), n(9)});
    break;
  case SPT_ELLIPSE:
  case SPT_POLYGON:
  case SPT_BITMAP:
    cat(" (%d,%d):%dW,%dH", {n(1), n(5), n(9), n(13)});
    break;
  case SPT_BSPLINE2:
  case SPT_BSPLINE3:
  case SPT_BSPLINE2_CLOSED:
  case SPT_BSPLINE3_CLOSED:
    cat(" %d", {n(1)});
    break;
  case SPT_MESH:
    cat(" %dV,%dT", {n(1), n(5)});
    break;
  case SPT_SHIFTABLE_MESH:
    cat(" %dV,%dT", {n(13), n(17)});
    break;
  }
  return StrNew(buf, CurrentTask()->data_heap);
}
