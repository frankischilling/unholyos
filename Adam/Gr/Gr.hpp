#pragma once

#include "../../Kernel/KernelA.hpp"

enum : uint8_t
{
  SPT_END,
  SPT_COLOR,
  SPT_DITHER_COLOR,
  SPT_THICK,
  SPT_PLANAR_SYMMETRY,
  SPT_TRANSFORM_ON,
  SPT_TRANSFORM_OFF,
  SPT_SHIFT,
  SPT_PT,
  SPT_POLYPT,
  SPT_LINE,
  SPT_POLYLINE,
  SPT_RECT,
  SPT_ROTATED_RECT,
  SPT_CIRCLE,
  SPT_ELLIPSE,
  SPT_POLYGON,
  SPT_BSPLINE2,
  SPT_BSPLINE2_CLOSED,
  SPT_BSPLINE3,
  SPT_BSPLINE3_CLOSED,
  SPT_FLOOD_FILL,
  SPT_FLOOD_FILL_NOT,
  SPT_BITMAP,
  SPT_MESH,
  SPT_SHIFTABLE_MESH,
  SPT_ARROW,
  SPT_TEXT,
  SPT_TEXT_BOX,
  SPT_TEXT_DIAMOND,
  SPT_TYPES_NUM
};

constexpr uint8_t SPG_TYPE_MASK = 0x7F;
constexpr uint8_t SPF_SEL = 0x80;

struct [[gnu::packed]] CMeshTri
{
  int32_t color, nums[3];
};

struct [[gnu::packed]] CSpriteBase
{
  uint8_t type;
};

struct [[gnu::packed]] CSpriteColor
{
  uint8_t type, color;
};

struct [[gnu::packed]] CSpriteDitherColor
{
  uint8_t type;
  uint16_t dither_color;
};

struct [[gnu::packed]] CSpriteT
{
  uint8_t type;
  int32_t thick;
};

struct [[gnu::packed]] CSpritePt
{
  uint8_t type;
  int32_t x1, y1;
};

struct [[gnu::packed]] CSpritePtRad
{
  CSpritePt p;
  int32_t radius;
};

struct [[gnu::packed]] CSpritePtPt
{
  CSpritePt p;
  int32_t x2, y2;
};

struct [[gnu::packed]] CSpritePtPtAng
{
  CSpritePtPt pp;
  double angle;
};

struct [[gnu::packed]] CSpritePtWH
{
  CSpritePt p;
  int32_t width, height;
};

struct [[gnu::packed]] CSpritePtWHU8s
{
  CSpritePtWH pwh;
};

struct [[gnu::packed]] CSpritePtWHAng
{
  CSpritePtWH pwh;
  double angle;
};

struct [[gnu::packed]] CSpritePtWHAngSides
{
  CSpritePtWHAng pwha;
  int32_t sides;
};

// Variable-length data follows these headers directly in the sprite stream.
struct [[gnu::packed]] CSpriteNumU8s
{
  uint8_t type;
  int32_t num;
};

struct [[gnu::packed]] CSpriteNumPtU8s
{
  uint8_t type;
  int32_t num, x, y;
};

struct [[gnu::packed]] CSpritePtStr
{
  CSpritePt p;
};

struct [[gnu::packed]] CSpriteMeshU8s
{
  uint8_t type;
  int32_t vertex_cnt, tri_cnt;
};

struct [[gnu::packed]] CSpritePtMeshU8s
{
  uint8_t type;
  int32_t x, y, z, vertex_cnt, tri_cnt;
};

struct [[gnu::packed]] CSprite
{
  CSprite *next, *last;
  union {
    uint8_t type;
    CSpriteBase b;
    CSpriteColor c;
    CSpriteDitherColor d;
    CSpriteT t;
    CSpritePt p;
    CSpritePtPt pp;
    CSpritePtPtAng ppa;
    CSpritePtRad pr;
    CSpritePtWHU8s pwhu;
    CSpritePtWHAng pwha;
    CSpritePtWHAngSides pwhas;
    CSpriteNumU8s nu;
    CSpriteNumPtU8s npu;
    CSpriteMeshU8s mu;
    CSpritePtMeshU8s pmu;
    CSpritePtStr ps;
  };
};

static_assert(sizeof(CSprite) == 45 && offsetof(CSprite, type) == 16 &&
              offsetof(CSprite, pwhas) == 16 && offsetof(CSprite, ps) == 16 &&
              sizeof(CSpritePtWHU8s) == 17);
static_assert(sizeof(CMeshTri) == 16 && offsetof(CMeshTri, nums) == 4 &&
              sizeof(CSpriteBase) == 1 && sizeof(CSpriteColor) == 2 &&
              sizeof(CSpriteDitherColor) == 3 && sizeof(CSpriteT) == 5 &&
              sizeof(CSpritePt) == 9 && offsetof(CSpritePt, x1) == 1 &&
              sizeof(CSpritePtRad) == 13 && sizeof(CSpritePtPt) == 17 &&
              sizeof(CSpritePtPtAng) == 25);
static_assert(sizeof(CSpritePtWH) == 17 && offsetof(CSpritePtWH, width) == 9 &&
              offsetof(CSpritePtWH, height) == 13 &&
              sizeof(CSpritePtWHAng) == 25 &&
              sizeof(CSpritePtWHAngSides) == 29 && sizeof(CSpriteNumU8s) == 5 &&
              sizeof(CSpriteNumPtU8s) == 13 && sizeof(CSpriteMeshU8s) == 9 &&
              sizeof(CSpritePtMeshU8s) == 21);
static_assert(offsetof(CSpriteMeshU8s, vertex_cnt) == 1 &&
              offsetof(CSpriteMeshU8s, tri_cnt) == 5 &&
              offsetof(CSpritePtMeshU8s, x) == 1 &&
              offsetof(CSpritePtMeshU8s, vertex_cnt) == 13 &&
              offsetof(CSpritePtMeshU8s, tri_cnt) == 17);
static_assert(offsetof(CSpritePtPtAng, angle) == 17 &&
              offsetof(CSpritePtWHAng, angle) == 17 &&
              offsetof(CSpritePtWHAngSides, sides) == 25 &&
              offsetof(CSpriteNumU8s, num) == 1);
static_assert(sizeof(CSpritePtStr) == 9 && offsetof(CSpritePtStr, p) == 0);

extern int64_t sprite_elem_base_sizes[SPT_TYPES_NUM];
extern const int64_t *sprite_source_sizes;
extern const uint8_t *polypt_map;
extern "C" int64_t Gr3MeshCpp(CDC *dc, int64_t vertex_cnt, CD3I32 *p,
                              int64_t tri_cnt, const CMeshTri *tri);
int64_t SpriteRecordStep(const uint8_t *elem);
size_t SpriteElemSize(const uint8_t *elem, size_t available);
size_t SpriteSize(const uint8_t *elems, size_t available);
int64_t SpriteTypeMask(const uint8_t *elems, size_t available);
bool Sprite3(CDC &dc, int64_t x, int64_t y, int64_t z, const uint8_t *elems,
             size_t available, bool just_one_elem = false);

extern "C" int64_t SpriteElemQuedBaseSize(int64_t type);
extern "C" int64_t SpriteElemSizeCpp(const CSprite *tmpg);
extern "C" int64_t SpriteSizeCpp(const uint8_t *elems);
extern "C" int64_t SpriteTypeMaskCpp(const uint8_t *elems);
extern "C" void SpriteSelAllCpp(uint8_t *elems, uint8_t val);
extern "C" void Sprite2CodeCpp(CDoc *doc, const uint8_t *elems);
extern "C" uint8_t *Code2SpriteCpp(CDoc *doc, int64_t *size);
extern "C" uint8_t *DC2SpriteCpp(CDC *tmpb);
extern "C" void Sprite3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                           const uint8_t *elems, uint8_t just_one_elem);
extern "C" CDocEntryBase *DocSpriteCpp(CDoc *doc, const uint8_t *elems,
                                       const char *fmt);
extern "C" CDocEntryBase *SpriteCpp(const uint8_t *elems, const char *fmt);
