#include "Gr.hpp"
#include "../DolDoc/DolDoc.hpp"
#include <bit>
#include <initializer_list>

static uint64_t SpriteCodeI32(const uint8_t *src)
{
  int32_t n;
  __builtin_memcpy(&n, src, sizeof(n));
  return int64_t(n);
}

static uint64_t SpriteCodeDegrees(const uint8_t *src)
{
  constexpr auto pi = std::bit_cast<uint64_t>(3.141592653589793);
  constexpr auto tau = std::bit_cast<uint64_t>(6.283185307179586);
  uint64_t angle;
  __builtin_memcpy(&angle, src, sizeof(angle));
  angle = F64RemBits(angle, tau);
  if (F64CompareBits(angle, pi) >= 0)
    angle = F64SubBits(angle, tau);
  else if (F64CompareBits(angle, pi | (1ULL << 63)) < 0)
    angle = F64AddBits(angle, tau);
  return F64MulBits(angle, F64DivBits(F64FromI64(180), pi));
}

static void SpriteElem2Code(CDoc *doc, const uint8_t *elem)
{
  char buf[144];
  if (!doc)
    doc = DocPut();
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  auto type = *elem & SPG_TYPE_MASK;
  auto print = [&](const char *fmt, std::initializer_list<uint64_t> args = {}) {
    if (args.size())
      DocPrintCpp(doc, fmt, args.size(), args.begin());
    else
      DocPutS(*doc, fmt, StrLen(fmt));
  };
  auto n = [elem](size_t offset) { return SpriteCodeI32(elem + offset); };
  constexpr auto x1 = offsetof(CSpritePt, x1), y1 = offsetof(CSpritePt, y1);
  constexpr auto x2 = offsetof(CSpritePtPt, x2), y2 = offsetof(CSpritePtPt, y2);
  constexpr auto w = offsetof(CSpritePtWH, width), h = offsetof(CSpritePtWH, height);
  print("%Z", {uint64_t(type), reinterpret_cast<uintptr_t>("ST_SPRITE_ELEM_CODES")});
  switch (type) {
  case SPT_COLOR:
  case SPT_DITHER_COLOR: {
    uint32_t color = elem[1];
    if (type == SPT_DITHER_COLOR)
      color |= ROPF_DITHER | (uint32_t(elem[2]) << 16);
    print("{%s}", {reinterpret_cast<uintptr_t>(Color2StrCpp(buf, color))});
    break;
  }
  case SPT_TRANSFORM_ON:
    print("{ON}");
    break;
  case SPT_TRANSFORM_OFF:
    print("{OFF}");
    break;
  case SPT_LINE:
  case SPT_ARROW:
  case SPT_PLANAR_SYMMETRY:
    print("{(%d,%d),(%d,%d)}", {n(x1), n(y1), n(x2), n(y2)});
    break;
  case SPT_RECT:
    print("{(%d,%d):(%d,%d)}", {n(x1), n(y1), n(x2)-n(x1), n(y2)-n(y1)});
    break;
  case SPT_ROTATED_RECT:
    print("{(%d,%d):(%d,%d),%0.4f}",
          {n(x1), n(y1), n(x2)-n(x1), n(y2)-n(y1),
           SpriteCodeDegrees(elem + offsetof(CSpritePtPtAng, angle))});
    break;
  case SPT_PT:
  case SPT_FLOOD_FILL:
  case SPT_SHIFT:
    print("{(%d,%d)}", {n(x1), n(y1)});
    break;
  case SPT_FLOOD_FILL_NOT:
    print("{(%d,%d),TRUE}", {n(x1), n(y1)});
    break;
  case SPT_CIRCLE:
    print("{(%d,%d):%d}", {n(x1), n(y1), n(offsetof(CSpritePtRad, radius))});
    break;
  case SPT_THICK:
    print("{%d}", {n(offsetof(CSpriteT, thick))});
    break;
  case SPT_ELLIPSE:
    print("{(%d,%d):(%d,%d),%0.4f}",
          {n(x1), n(y1), n(w), n(h),
           SpriteCodeDegrees(elem + offsetof(CSpritePtWHAng, angle))});
    break;
  case SPT_POLYGON:
    print("{%d,(%d,%d):(%d,%d),%0.4f}",
          {n(offsetof(CSpritePtWHAngSides, sides)), n(x1), n(y1), n(w), n(h),
           SpriteCodeDegrees(elem + offsetof(CSpritePtWHAng, angle))});
    break;
  case SPT_TEXT:
  case SPT_TEXT_BOX:
  case SPT_TEXT_DIAMOND:
    print("{(%d,%d),\"%Q\"}",
          {n(x1), n(y1), reinterpret_cast<uintptr_t>(elem + sizeof(CSpritePtStr))});
    break;
  case SPT_POLYLINE:
  case SPT_BSPLINE2:
  case SPT_BSPLINE3:
  case SPT_BSPLINE2_CLOSED:
  case SPT_BSPLINE3_CLOSED: {
    bool spline = type != SPT_POLYLINE;
    int64_t num = n(offsetof(CSpriteNumU8s, num));
    auto *p = elem + sizeof(CSpriteNumU8s);
    print("{");
    for (int64_t i = 0; i < num; i++, p += spline ? 12 : 8) {
      uint64_t x = SpriteCodeI32(p), y = SpriteCodeI32(p + 4);
      if (spline)
        print("(%d,%d,%d)", {x, y, SpriteCodeI32(p + 8)});
      else
        print("(%d,%d)", {x, y});
      if (i + 1 < num)
        print((i & 3) == 3 ? ",\n" : ",");
    }
    if (!spline)
      print("}");
    else if (type == SPT_BSPLINE2 || type == SPT_BSPLINE3)
      print(",FALSE}");
    else
      print(",TRUE}");
    break;
  }
  case SPT_POLYPT: {
    print("{(%d,%d),",
          {n(offsetof(CSpriteNumPtU8s, x)), n(offsetof(CSpriteNumPtU8s, y))});
    auto *p = elem + sizeof(CSpriteNumPtU8s);
    int64_t num = n(offsetof(CSpriteNumPtU8s, num));
    int col = 16;
    for (int64_t i = 0; i < num; i++) {
      unsigned shift = i * 3 & 7;
      auto *byte = p + i * 3 / 8;
      uint64_t value = *byte >> shift;
      if (shift > 5)
        value |= uint64_t(byte[1]) << (8 - shift);
      char digit = '0' + (value & 7);
      DocPutS(*doc, &digit, 1);
      if (++col >= 64 && i + 1 < num) {
        print("\n");
        col = 0;
      }
    }
    print("}");
    break;
  }
  case SPT_BITMAP: {
    int64_t width = n(w), height = n(h), width_internal = (width + 7) & ~7LL;
    print("{(%d,%d):(%d,%d),\n",
          {n(x1), n(y1), uint64_t(width), uint64_t(height)});
    auto k = width_internal < 80 ? width_internal : 64;
    auto *p = elem + sizeof(CSpritePtWHU8s);
    int64_t col = 0;
    for (int64_t j = 0; j < height; j++)
      for (int64_t i = 0; i < width_internal; i++, p++) {
        // Each byte is a separate DolDoc insertion in SpriteElem2Code.
        char ch = i >= width ? '_'
                  : *p < 16  ? "0123456789ABCDEF"[*p]
                             : CH_SHIFT_SPACE;
        DocPutS(*doc, &ch, 1);
        if (++col >= k && (i + 1 < width_internal || j + 1 < height)) {
          print("\n");
          col = 0;
        }
      }
    print("}");
    break;
  }
  case SPT_MESH:
  case SPT_SHIFTABLE_MESH: {
    bool shift = type == SPT_SHIFTABLE_MESH;
    if (shift)
      print("{TRUE,(%d,%d,%d):",
            {n(offsetof(CSpritePtMeshU8s, x)), n(offsetof(CSpritePtMeshU8s, y)),
             n(offsetof(CSpritePtMeshU8s, z))});
    else
      print("{FALSE,");
    int64_t vertex_cnt = n(shift ? offsetof(CSpritePtMeshU8s, vertex_cnt)
                              : offsetof(CSpriteMeshU8s, vertex_cnt));
    int64_t tri_cnt = n(shift ? offsetof(CSpritePtMeshU8s, tri_cnt)
                           : offsetof(CSpriteMeshU8s, tri_cnt));
    auto *p = elem + (shift ? sizeof(CSpritePtMeshU8s) : sizeof(CSpriteMeshU8s));
    int col = shift ? 1 : 0;
    for (int64_t i = 0; i < vertex_cnt; i++, p += sizeof(CD3I32)) {
      print("(%d,%d,%d)",
            {SpriteCodeI32(p), SpriteCodeI32(p + 4), SpriteCodeI32(p + 8)});
      if (i + 1 < vertex_cnt)
        print(",");
      if (++col == 4) {
        print("\t//%d\n", {uint64_t(i)});
        col = 0;
      }
    }
    print(":");
    for (int64_t i = 0; i < tri_cnt; i++, p += sizeof(CMeshTri)) {
      print("(%s,%d,%d,%d)",
            {reinterpret_cast<uintptr_t>(Color2StrCpp(buf, SpriteCodeI32(p))),
             SpriteCodeI32(p + 4), SpriteCodeI32(p + 8), SpriteCodeI32(p + 12)});
      if (i + 1 < tri_cnt)
        print(",");
      if (++col >= 3 && i + 1 < tri_cnt) {
        print("\n");
        col = 0;
      }
    }
    print("}");
    break;
  }
  }
  print(";\n");
}

extern "C" void SpriteElem2CodeCpp(CDoc *doc, const CSprite *tmpg)
{
  if (tmpg)
    SpriteElem2Code(doc, &tmpg->type);
}

extern "C" void Sprite2CodeCpp(CDoc *doc, const uint8_t *elems)
{
  while (elems && (*elems & SPG_TYPE_MASK)) {
    SpriteElem2Code(doc, elems);
    const auto bytes = SpriteRecordStep(elems);
    if (bytes <= 0)
      break;
    elems += bytes;
  }
}
