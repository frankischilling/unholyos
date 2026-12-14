#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"

extern "C" uint64_t GrClampCpp(CDC *dc, int64_t *left, int64_t *top,
                               int64_t *right, int64_t *bottom, int64_t width,
                               int64_t height)
{
  if (!dc)
    dc = gr.dc;
  *left = *top = 0;
  *right = static_cast<int64_t>(dc->width) - 1;
  *bottom = static_cast<int64_t>(dc->height) - 1;
  if (dc->flags & DCF_SCRN_BITMAP) {
    auto *task = dc->win_task;
    if (GR_WIDTH - 1 < *right)
      *right = GR_WIDTH - 1;
    if (GR_HEIGHT - 1 < *bottom)
      *bottom = GR_HEIGHT - 1;
    if (task->pix_left > *left)
      *left = task->pix_left;
    if (task->pix_top > *top)
      *top = task->pix_top;
    if (task->pix_right < *right)
      *right = task->pix_right;
    if (task->pix_bottom < *bottom)
      *bottom = task->pix_bottom;
  }
  *left -= static_cast<uint64_t>(width);
  *right += static_cast<uint64_t>(width);
  *top -= static_cast<uint64_t>(height);
  *bottom += static_cast<uint64_t>(height);
  return *left <= *right && *top <= *bottom;
}

static void GrWinCoords(const CTask *task, int64_t &x, int64_t &y)
{
  x = static_cast<uint64_t>(x) + task->pix_left + task->scroll_x;
  y = static_cast<uint64_t>(y) + task->pix_top + task->scroll_y;
}

extern "C" bool DCClipLine(CDC *dc, int64_t *x1, int64_t *y1, int64_t *x2,
                           int64_t *y2, int64_t width = 0, int64_t height = 0)
{
  int64_t left, top, right, bottom;
  if (!GrClampCpp(dc, &left, &top, &right, &bottom, width, height))
    return false;
  if (dc->flags & DCF_SCRN_BITMAP) {
    GrWinCoords(dc->win_task, *x1, *y1);
    GrWinCoords(dc->win_task, *x2, *y2);
  }
  return ClipLineCpp(x1, y1, x2, y2, left, top, right, bottom);
}

bool GrPixelVisible(const CDC *dc, int64_t x, int64_t y, bool skip_top_task)
{
  if (!(dc->flags & DCF_SCRN_BITMAP) || (dc->flags & DCF_ON_TOP))
    return true;
  auto *task = dc->win_task;
  return (skip_top_task && task->next_task == sys_winmgr_task) ||
         !IsPixCovered0Cpp(task, x, y);
}

static bool GrClipPoint(CDC *dc, int64_t &x, int64_t &y)
{
  if (dc->flags & DCF_SCRN_BITMAP) {
    auto *task = dc->win_task;
    GrWinCoords(task, x, y);
    if (x < task->pix_left || x > task->pix_right || y < task->pix_top ||
        y > task->pix_bottom)
      return false;
  }
  return 0 <= x && x < dc->width && 0 <= y && y < dc->height &&
         GrPixelVisible(dc, x, y, true);
}

extern "C" uint64_t GrPlotCpp(CDC *dc, int64_t x, int64_t y)
{
  if (!dc)
    dc = gr.dc;
  auto *db = dc->depth_buf;
  dc->depth_buf = nullptr;
  auto res = GrPlot1(dc, x, y);
  dc->depth_buf = db;
  return res;
}

bool GrPlot1(CDC *dc, int64_t x, int64_t y)
{
  if (dc->brush) {
    const auto old_color = dc->color;
    if (dc->color.c0.rop != ROPB_COLLISION)
      dc->color.c0.rop = ROPB_MONO;
    if (dc->depth_buf)
      GrBlot3Cpp(dc, x, y, dc->db_z, dc->brush);
    else
      GrBlotCpp(dc, x, y, dc->brush);
    dc->color = old_color;
  } else if (GrClipPoint(dc, x, y))
    GrPlot0Cpp(dc, x, y);
  return true;
}

extern "C" int64_t GrPeekCpp(CDC *dc, int64_t x, int64_t y)
{
  if (!dc)
    dc = gr.dc;
  return GrClipPoint(dc, x, y) ? GrPeek0Cpp(dc, x, y) : -1;
}

struct CFFRay
{
  int64_t state, x, y, j, x1, ray_len, ray_len2;
};
static_assert(sizeof(CFFRay)==56 && offsetof(CFFRay,ray_len2)==48);

// GrRayLenMinus only reads the raster and coverage map. Skip consecutive
// rejected starts without advancing depth, color or random state.
// Return -1 if only GrRayLenMinus can decide whether the seed matches.
static int64_t GrSkipRaySeeds(CDC *dc,int64_t x,int64_t y,int64_t count)
{
  if (x<INT32_MIN || x>INT32_MAX || y<INT32_MIN || y>INT32_MAX ||
      count>dc->width_internal)
    return -1;
  const bool screen=dc->flags&DCF_SCRN_BITMAP;
  int64_t left=0,right=dc->width-1;
  if (screen) {
    auto *task=dc->win_task;
    if (!task || task->pix_left<0 || (task->pix_left&7) ||
        task->pix_right<task->pix_left || task->pix_right>=dc->width ||
        task->pix_top<0 || task->pix_bottom<task->pix_top ||
        task->pix_bottom>=dc->height ||
        task->scroll_x<INT32_MIN || task->scroll_x>INT32_MAX ||
        task->scroll_y<INT32_MIN || task->scroll_y>INT32_MAX)
      return -1;
    x+=task->scroll_x;
    y+=task->scroll_y;
    if (y<0)
      return count;
    left=task->pix_left;
    right=task->pix_right;
    x+=left;
    y+=task->pix_top;
    if (y>task->pix_bottom)
      return count;
  }
  if (y<0 || y>=dc->height || x<left)
    return count;
  int64_t skipped=0;
  if (x>right) {
    skipped=x-right;
    if (skipped>=count)
      return count;
    x=right;
  }
  const auto *row = dc->body + y * dc->width_internal;
  const bool not_color = dc->flags & DCF_FILL_NOT_COLOR;
  const auto target = dc->color2.c0.color;
  const uint64_t repeated=uint64_t(target)*0x0101010101010101ULL;
  const auto ink = dc->color.c0.color;
  const bool reject_ink = (ink == target) == not_color;
  const auto painted = uint64_t(ink) * 0x0101010101010101ULL;
  while (skipped < count && x >= left) {
    // A return visit often crosses a whole row of already painted cells.
    // Reject four at once only when none can supply a seed.
    if (reject_ink && (x & 7) == 7 && count - skipped >= 32 && x - left >= 31) {
      uint64_t words[4];
      __builtin_memcpy(words, row + x - 31, sizeof(words));
      if (words[3] == painted && words[2] == painted && words[1] == painted &&
          words[0] == painted) {
        skipped += 32;
        x -= 32;
        continue;
      }
    }
    int64_t n = (x & 7) + 1;
    if (n > count - skipped)
      n = count - skipped;
    uint64_t word;
    __builtin_memcpy(&word, row + (x & ~7), 8);
    auto matches = GrRayDiff(word ^ repeated);
    if (!not_color)
      matches ^= 0x8080808080808080ULL;
    matches <<= (7 - (x & 7)) * 8;
    if (matches) {
      // Coverage is constant within a cell. Look it up only if the
      // search range contains a matching pixel.
      const auto before = __builtin_clzll(matches) / 8;
      if (before < n && (!screen || GrPixelVisible(dc, x - before, y, false)))
        return skipped + before;
    }
    skipped+=n;
    x-=n;
  }
  return x<left ? count : skipped;
}

extern "C" int64_t GrFloodFillRay(CDC *dc, int64_t x, int64_t y, int64_t z,
                                  int32_t *db)
{
  constexpr size_t count = 0x80000;
  auto *base = reinterpret_cast<CFFRay *>(MAllocCpp(sizeof(CFFRay) * count, nullptr));
  if (!base)
    return 0;
  size_t i = 0;
  int64_t res = 0;
  // A task's own offscreen bitmap needs no window coverage checks. Keep
  // checking each seed on shared screens and drawing aliases under SMP.
  const bool own_bitmap = !(dc->flags & (DCF_SCRN_BITMAP | DCF_ALIAS)) &&
                          dc->mem_task == CurrentTask() &&
                          dc->win_task == dc->mem_task;
  const bool skip_seeds =
      dc->body && dc->width > 0 && dc->width <= GR_WIDTH && dc->height > 0 &&
      dc->height <= GR_HEIGHT && dc->width_internal == ((dc->width + 7) & ~7) &&
      __builtin_bit_cast(uint32_t, dc->color2) <= UINT8_MAX &&
      (own_bitmap || __atomic_load_n(&mp_cnt, __ATOMIC_RELAXED) == 1);
  base[0] = {0, x, y, 0, 0, 0, 0};
  for (;;) {
    auto &f = base[i];
    switch (f.state) {
    case 0:
      f.state++;
      res += f.ray_len = GrRayLen(dc, &f.x, f.y, z, db);
      if (i && !base[i - 1].ray_len2) {
        // The left count includes the seed. Subtract only the pixels
        // to its right, using the endpoint in the parent's coordinates.
        auto &parent = base[i - 1];
        parent.ray_len2 = f.ray_len - (f.x - parent.x1);
      }
      f.y--;
      f.j = f.ray_len;
      f.x1 = f.x;
      [[fallthrough]];
    case 1:
    case 4: {
      const auto skipped =
          skip_seeds && f.j > 0 ? GrSkipRaySeeds(dc, f.x1, f.y, f.j) : -1;
      if (skipped > 0) {
        f.j -= skipped;
        f.x1 -= skipped;
      }
      if (f.j > 0) {
        f.state++;
        // A depth rejection can shorten the painted ray independently
        // of the color scan. Only reuse a confirmed, depth-free run.
        const bool reuse = skipped >= 0 && !db;
        f.ray_len2 = reuse ? 0 : GrRayLenMinus(dc, f.x1, f.y);
        if (reuse || f.ray_len2) {
          if (i + 1 == count)
            goto done;
          base[i + 1] = {0, f.x1, f.y, 0, 0, 0, 0};
          i++;
        }
      } else
        f.state += 2;
      break;
    }
    case 2:
    case 5:
      f.state--;
      f.j -= f.ray_len2 + 1;
      f.x1 -= f.ray_len2 + 1;
      break;
    case 3:
      f.state++;
      f.y += 2;
      f.j = f.ray_len;
      f.x1 = f.x;
      break;
    case 6:
      if (!i)
        goto done;
      i--;
      break;
    }
  }
done:
  Free(base);
  return res;
}

extern "C" int64_t GrFloodFillCpp(CDC *dc, int64_t x, int64_t y,
                                  bool not_color, int64_t z, int32_t *db)
{
  if (!dc)
    dc = gr.dc;
  if (dc->flags & DCF_DONT_DRAW)
    return 0;
  int64_t res = 0;
  auto old_flags = dc->flags;
  auto old_color2 = dc->color2;
  auto *old_brush = dc->brush;
  dc->brush = nullptr;
  int64_t j = GrPeekCpp(dc, x, y);
  if (j >= 0) {
    if (not_color) {
      dc->color2 = {{dc->color.c0.color, 0}, {0, 0}};
      dc->flags |= DCF_FILL_NOT_COLOR;
      if (j != dc->color2.c0.color)
        res = GrFloodFillRay(dc, x, y, z, db);
    } else {
      dc->color2 = {{uint8_t(j), 0}, {0, 0}};
      if (j != dc->color.c0.color ||
          ((dc->color.c1.rop & ROPBF_DITHER) &&
           dc->color.c0.color != dc->color.c1.color)) {
        dc->flags &= ~DCF_FILL_NOT_COLOR;
        res = GrFloodFillRay(dc, x, y, z, db);
      }
    }
  }
  dc->brush = old_brush;
  dc->flags = old_flags;
  dc->color2 = old_color2;
  return res;
}

extern "C" void GrFloodFillHC();
extern "C" {
uintptr_t gr_flood_fill_source;
}

void GrBindFloodFillSource(CHashFun &fill)
{
  auto *entry = reinterpret_cast<uint8_t *>(GrFloodFillHC);
  if (fill.exe_addr != entry) {
    __atomic_store_n(&gr_flood_fill_source,
                     reinterpret_cast<uintptr_t>(fill.exe_addr),
                     __ATOMIC_RELEASE);
    fill.exe_addr = entry;
  }
}

static int64_t GrFillCircleRows(CDC *dc, int64_t cx, int64_t cy, int64_t z,
                                int64_t diameter, bool vertical, int64_t i,
                                int64_t end)
{
  const int64_t r = diameter >> 1;
  const uint64_t rr = uint64_t(r + 1) * (r + 1);
  const int64_t center = vertical ? cy : cx, across = vertical ? cx : cy;
  int64_t res = 0;
  for (; i < end; i++) {
    int64_t lo, hi, axis = uint64_t(across) + i - r;
    if (diameter < GR_PEN_BRUSHES_NUM) {
      lo = uint64_t(center) + gr.circle_lo[diameter][i];
      hi = uint64_t(center) + gr.circle_hi[diameter][i];
    } else {
      uint64_t dy = i - r;
      auto root = F64SqrtBits(F64FromI64(rr - dy * dy));
      auto mid = F64FromI64(center);
      lo = F64ToI64(F64AddBits(mid, root ^ (1ULL << 63)), 0x0C00);
      hi = F64ToI64(F64AddBits(mid, root), 0x0C00);
    }
    res += vertical ? GrVLineCpp(dc, axis, lo, hi, z, z)
                    : GrHLineCpp(dc, lo, hi, axis, z, z);
  }
  return res;
}

extern "C" int64_t GrFillSemiCircle(CDC *dc, int64_t cx, int64_t cy, int64_t z,
                                    int64_t diameter, int64_t n)
{
  if (diameter < 1 || uint64_t(n) > 7)
    return 0;
  const bool vertical = n & 2, upper = !(n & 1);
  const auto end =
      int64_t(uint64_t(diameter) + (diameter >= GR_PEN_BRUSHES_NUM));
  const auto r = diameter >> 1;
  return GrFillCircleRows(dc, cx, cy, z, diameter, vertical, upper ? 0 : r + 1,
                          upper ? r : end);
}

extern "C" int64_t GrFillCircleCpp(CDC *dc, int64_t cx, int64_t cy, int64_t z,
                                   int64_t diameter)
{
  if (diameter < 1)
    return 0;
  const auto end =
      int64_t(uint64_t(diameter) + (diameter >= GR_PEN_BRUSHES_NUM));
  return GrFillCircleRows(dc, cx, cy, z, diameter, false, 0, end);
}

extern "C" bool GrPlot3BCpp(CDC *dc, int64_t x, int64_t y, int64_t z)
{
  if (!dc)
    dc = gr.dc;
  CD3I64 p{x, y, z};
  const auto was_transform = dc->flags & DCF_TRANSFORMATION;
  if (was_transform) {
    DCTransformPoint(*dc, p);
    dc->flags &= ~DCF_TRANSFORMATION;
  }
  const auto was_symmetry = dc->flags & DCF_SYMMETRY;
  if (was_symmetry) {
    auto mirror = p;
    DCReflectCpp(dc, &mirror.x, &mirror.y, &mirror.z);
    dc->flags &= ~DCF_SYMMETRY;
    dc->db_z = mirror.z;
    GrPlot1(dc, mirror.x, mirror.y);
  }
  if (!was_symmetry || !(dc->flags & DCF_JUST_MIRROR)) {
    dc->db_z = p.z;
    GrPlot1(dc, p.x, p.y);
  }
  dc->flags |= was_transform | was_symmetry;
  return true;
}

extern "C" bool GrPlot3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z)
{
  if (!dc)
    dc = gr.dc;
  const auto old_color = dc->color;
  if (GrThinOffscreen(*dc) && GrThinDirect(*dc)) {
    // GrPlot3 sets db_z even when GrPlot1 clips the sample.
    dc->db_z = z;
    if (0 <= x && x < dc->width && 0 <= y && y < dc->height)
      GrThinPixel(dc->body[dc->width_internal * y + x], old_color.c0);
    dc->color = old_color;
    return true;
  }
  CD3I64 p{x, y, z};
  const auto was_transform = dc->flags & DCF_TRANSFORMATION;
  if (was_transform) {
    DCTransformPoint(*dc, p);
    dc->flags &= ~DCF_TRANSFORMATION;
  }
  const auto was_symmetry = dc->flags & DCF_SYMMETRY;
  if (was_symmetry) {
    auto mirror = p;
    DCReflectCpp(dc, &mirror.x, &mirror.y, &mirror.z);
    dc->flags &= ~DCF_SYMMETRY;
    GrPlot3Cpp(dc, mirror.x, mirror.y, mirror.z);
  }
  if (!was_symmetry || !(dc->flags & DCF_JUST_MIRROR)) {
    x = p.x;
    y = p.y;
    dc->db_z = p.z;
    const auto w = dc->thick >> 1;
    if (dc->brush || w <= 0)
      GrPlot1(dc, x, y);
    else if (dc->thick < int32_t(GR_PEN_BRUSHES_NUM)) {
      const auto thick = dc->thick;
      if (dc->color.c0.rop != ROPB_COLLISION)
        dc->color.c0.rop = ROPB_MONO;
      const int64_t left = uint64_t(x) - w, top = uint64_t(y) - w;
      auto blot = [&](CDC *pen) {
        return dc->depth_buf ? GrBlot3Cpp(dc, left, top, p.z, pen)
                             : GrBlotCpp(dc, left, top, pen);
      };
      bool record;
      if (dc->color.c1.rop & ROPBF_DITHER) {
        dc->color.c1.rop = dc->color.c0.rop;
        const bool odd = (left ^ top) & 1;
        blot(odd ? gr.odd_pen_brushes[thick] : gr.even_pen_brushes[thick]);
        dc->color.c0 = dc->color.c1;
        record =
            blot(odd ? gr.even_pen_brushes[thick] : gr.odd_pen_brushes[thick]);
      } else if (dc->color.c0.rop == ROPB_COLLISION)
        record = dc->color.c0.color != dc->bkcolor.c0.color &&
                 dc->color.c0.color != TRANSPARENT &&
                 blot(gr.collision_pen_brushes[thick]);
      else
        record = blot(gr.pen_brushes[thick]);
      if (record) {
        if (dc->flags & DCF_SCRN_BITMAP)
          GrWinCoords(dc->win_task, x, y);
        if (dc->flags & DCF_LOCATE_NEAREST)
          GrNearest(dc, x, y);
        if (dc->flags & DCF_RECORD_EXTENTS) {
          const int64_t hi = w - !(thick & 1);
          GrExtents(dc, uint64_t(x) - w, uint64_t(y) - w, uint64_t(x) + hi,
                    uint64_t(y) + hi);
        }
      }
    } else
      GrFillCircleCpp(dc, x, y, p.z, dc->thick);
  }
  dc->color = old_color;
  dc->flags |= was_transform | was_symmetry;
  return true;
}

extern "C" bool GrLinePlot0(CDC *dc, int64_t x, int64_t y, int64_t z)
{
  if (GrPixelVisible(dc, x, y, true)) {
    dc->db_z = z;
    GrPlot0Cpp(dc, x, y);
  }
  return true;
}

extern "C" bool GrLinePlot(CDC *dc, int64_t x, int64_t y, int64_t z)
{
  dc->db_z = z;
  GrPlot1(dc, x, y);
  return true;
}

extern "C" {
uintptr_t gr_line_source;
void GrLineGuestHC();
}

void GrBindLineSource(CHashFun &line)
{
  auto *guest = reinterpret_cast<uint8_t *>(GrLineGuestHC);
  if (line.exe_addr != guest) {
    __atomic_store_n(&gr_line_source, reinterpret_cast<uintptr_t>(line.exe_addr),
                     __ATOMIC_RELEASE);
    line.exe_addr = guest;
  }
}

static void GrLineSolidWalk(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                            int64_t y2, uint8_t color, bool xor_color)
{
  int64_t dx = x2 - x1, dy = y2 - y1;
  const auto adx = AbsI64(dx), ady = AbsI64(dy);
  const auto d = static_cast<int64_t>(adx >= ady ? adx : ady);
  if (d) {
    dx = adx >= ady ? (dx < 0 ? -GR_SCALE : GR_SCALE) : GrFixed32(dx) / d;
    dy = ady > adx ? (dy < 0 ? -GR_SCALE : GR_SCALE) : GrFixed32(dy) / d;
  }
  uint64_t fx = GrFixed32(x1), fy = GrFixed32(y1);
  int64_t x = x1, y = y1;
  // The major coordinate advances by one, so no sample is duplicated.
  for (int64_t i = 0;; i++) {
    if (GrPixelVisible(dc, x, y, true)) {
      dc->db_z = 0;
      auto &dst = dc->body[dc->width_internal * y + x];
      if (xor_color)
        dst ^= color;
      else
        dst = color;
    }
    if (x == x2 && y == y2)
      break;
    // Line also plots the exact endpoint if division truncated the walk.
    if (i == d) {
      x = x2;
      y = y2;
    } else {
      fx += dx;
      fy += dy;
      x = static_cast<int32_t>(fx >> 32);
      y = static_cast<int32_t>(fy >> 32);
    }
  }
}

extern "C" int64_t GrLineSolidCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                                  int64_t y2, int64_t step, int64_t start)
{
  if (!dc || step != 1 || start || dc->brush || !dc->body ||
      dc->width <= 0 || dc->height <= 0 || dc->width_internal < dc->width ||
      ((dc->flags & DCF_SCRN_BITMAP) && !dc->win_task) ||
      (dc->flags & (DCF_LOCATE_NEAREST | DCF_RECORD_EXTENTS | DCF_DONT_DRAW)))
    return -1;
  const auto color = dc->color;
  const bool xor_color = color.c0.rop == ROPB_XOR;
  if ((color.c0.rop != ROPB_EQU && color.c0.rop != ROPB_MONO && !xor_color) ||
      (color.c1.rop & (ROPBF_DITHER | ROPBF_PROBABILITY_DITHER)))
    return -1;
  if (!DCClipLine(dc, &x1, &y1, &x2, &y2))
    return false;

  if ((dc->flags & DCF_SCRN_BITMAP) || (x1 != x2 && y1 != y2)) {
    GrLineSolidWalk(dc, x1, y1, x2, y2, color.c0.color, xor_color);
    return true;
  }
  dc->db_z = 0;
  if (y1 != y2) {
    const auto top = y1 < y2 ? y1 : y2;
    const auto bottom = y1 < y2 ? y2 : y1;
    if (xor_color) {
      for (auto y = top; y <= bottom; y++)
        dc->body[dc->width_internal * y + x1] ^= color.c0.color;
    } else {
      for (auto y = top; y <= bottom; y++)
        dc->body[dc->width_internal * y + x1] = color.c0.color;
    }
    return true;
  }
  const auto left = x1 <= x2 ? x1 : x2;
  const auto right = x1 <= x2 ? x2 : x1;
  auto *dst = dc->body + dc->width_internal * y1 + left;
  auto count = right - left + 1;
  if (xor_color) {
    for (int64_t i = 0; i < count; i++)
      dst[i] ^= color.c0.color;
    return true;
  }
  if (count >= 8) {
    const auto words = count / 4;
    MemSetU32(reinterpret_cast<uint32_t *>(dst), color.c0.color * 0x01010101U,
              words);
    dst += words * 4;
    count %= 4;
  }
  MemSet(dst, color.c0.color, count);
  return true;
}

extern "C" uint64_t GrLineCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                              int64_t y2, int64_t step, int64_t start)
{
  if (!dc)
    dc = gr.dc;
  auto solid = GrLineSolidCpp(dc, x1, y1, x2, y2, step, start);
  if (solid >= 0)
    return solid;
  auto *db = dc->depth_buf;
  dc->depth_buf = nullptr;
  bool res;
  if (step == 1 && !start && !dc->brush)
    res = DCClipLine(dc, &x1, &y1, &x2, &y2) &&
          Line(dc, x1, y1, 0, x2, y2, 0, GrLinePlot0, step, start);
  else
    res = Line(dc, x1, y1, 0, x2, y2, 0, GrLinePlot, step, start);
  dc->depth_buf = db;
  return res;
}

extern "C" bool GrCircleCpp(CDC *dc, int64_t cx, int64_t cy, int64_t radius,
                            int64_t step, uint64_t start, uint64_t length)
{
  if (!dc)
    dc = gr.dc;
  auto *db = dc->depth_buf;
  dc->depth_buf = nullptr;
  auto res = Circle(dc, cx, cy, 0, radius, GrLinePlot, step, start, length);
  dc->depth_buf = db;
  return res;
}

extern "C" bool GrEllipseCpp(CDC *dc, int64_t cx, int64_t cy, int64_t xr,
                             int64_t yr, uint64_t rotation, int64_t step,
                             uint64_t start, uint64_t length)
{
  if (!dc)
    dc = gr.dc;
  auto *db = dc->depth_buf;
  dc->depth_buf = nullptr;
  auto res = Ellipse(dc, cx, cy, 0, xr, yr, GrLinePlot, rotation, step, start,
                     length);
  dc->depth_buf = db;
  return res;
}

extern "C" bool GrRegPolyCpp(CDC *dc, int64_t cx, int64_t cy, int64_t xr,
                             int64_t yr, int64_t sides, uint64_t rotation,
                             int64_t step, uint64_t start, uint64_t length)
{
  if (!dc)
    dc = gr.dc;
  auto *db = dc->depth_buf;
  dc->depth_buf = nullptr;
  auto res = RegPoly(dc, cx, cy, 0, xr, yr, sides, GrLinePlot, rotation, step,
                     start, length);
  dc->depth_buf = db;
  return res;
}

extern "C" bool Gr2BezierCpp(CDC *dc, const CD3I32 *ctrl)
{
  return Bezier2(dc ? dc : gr.dc, ctrl, GrLinePlot);
}

extern "C" bool Gr3BezierCpp(CDC *dc, const CD3I32 *ctrl)
{
  return Bezier3(dc ? dc : gr.dc, ctrl, GrLinePlot);
}

extern "C" bool Gr2BSplineCpp(CDC *dc, const CD3I32 *ctrl, int64_t cnt, bool closed)
{
  return BSpline2(dc ? dc : gr.dc, ctrl, cnt, GrLinePlot, closed);
}

extern "C" bool Gr3BSplineCpp(CDC *dc, const CD3I32 *ctrl, int64_t cnt, bool closed)
{
  return BSpline3(dc ? dc : gr.dc, ctrl, cnt, GrLinePlot, closed);
}

static bool GrFatLineRectRange(const CDC &dc,int64_t first,int64_t last,
                               bool horizontal)
{
  // The fixed-point walk wraps at 32 bits. A single rectangle cannot wrap.
  if (first!=int32_t(first) || last!=int32_t(last))
    return false;
  if (!(dc.flags&DCF_SCRN_BITMAP))
    return true;
  const auto &task=*dc.win_task;
  const auto scroll=horizontal ? task.scroll_x : task.scroll_y;
  const auto origin=horizontal ? task.pix_left : task.pix_top;
  return scroll==int32_t(scroll) && origin==int32_t(origin);
}

static int64_t GrLineFat3(CDC *dc, const CD3I64 &p1, const CD3I64 &p2,
                          int64_t width, int64_t start)
{
  if (width <= 0)
    return 0;
  int64_t dx = uint64_t(p2.x) - p1.x, dy = uint64_t(p2.y) - p1.y,
          dz = uint64_t(p2.z) - p1.z;
  const auto adx = AbsI64(dx), ady = AbsI64(dy), adz = AbsI64(dz);
  const bool vertical = adx >= ady;
  const auto planar = vertical ? adx : ady;
  const bool z_axis = adz > planar;
  const auto distance = z_axis ? adz : planar;
  if (distance > INT64_MAX)
    return 0;
  const auto d = int64_t(distance);
  if (d) {
    dx = !z_axis && vertical ? (dx < 0 ? -GR_SCALE : GR_SCALE)
                             : GrFixed32(dx) / d;
    dy = !z_axis && !vertical ? (dy < 0 ? -GR_SCALE : GR_SCALE)
                              : GrFixed32(dy) / d;
    dz = z_axis ? (dz < 0 ? -GR_SCALE : GR_SCALE) : GrFixed32(dz) / d;
  }

  const auto skip = start > 0 ? uint64_t(start) : 0;
  uint64_t x = GrFixed32(p1.x) + skip * dx, y = GrFixed32(p1.y) + skip * dy,
           z = GrFixed32(p1.z) + skip * dz;
  auto cap = [&](int64_t n) {
    return GrFillSemiCircle(dc, int32_t(x >> 32), int32_t(y >> 32),
                            int32_t(z >> 32), width, n);
  };
  if (start >= d)
    return GrFillCircleCpp(dc, int32_t(x >> 32), int32_t(y >> 32),
                           int32_t(z >> 32), width);

  int64_t res = 0;
  if (width == 1) {
    for (int64_t i = start; i <= d; i++) {
      dc->db_z = int32_t(z >> 32);
      res += GrPlot1(dc, int32_t(x >> 32), int32_t(y >> 32));
      x += dx;
      y += dy;
      z += dz;
    }
    return res;
  }

  auto length = F64SqrtBits(F64FromI64(adx * adx + ady * ady));
  auto span = F64ToI64(
      F64DivBits(F64MulBits(F64FromI64(width), length), F64FromI64(planar)),
      0x0C00);
  const int64_t lo = span >> 1, hi = int64_t(uint64_t(span) - 1) >> 1;
  const bool forward = (vertical ? dx : dy) >= 0;
  const int64_t first = (vertical ? 2 : 0) + (forward ? 0 : 5);
  res += cap(first);
  if (!z_axis && !(vertical ? ady : adx) && start>=0 && span>0 &&
      dc->body && !dc->depth_buf &&
      !(dc->flags&(DCF_DONT_DRAW|DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS)) &&
      !(dc->color.c1.rop&ROPBF_PROBABILITY_DITHER) &&
      GrFatLineRectRange(*dc,vertical ? p1.x : p1.y,
                        vertical ? p2.x : p2.y,vertical)) {
    // Adjacent rows or columns cover the same rectangle. Keep both caps.
    const auto count=d-start+1;
    const uint64_t tail=d-start;
    const int64_t ix=int32_t(x>>32),iy=int32_t(y>>32);
    x+=tail*dx;
    y+=tail*dy;
    z+=tail*dz;
    if (vertical)
      res+=GrRectCpp(dc,forward ? ix : int32_t(x>>32),iy-lo,count,span);
    else
      res+=GrRectCpp(dc,ix-lo,forward ? iy : int32_t(y>>32),span,count);
    return res + cap(first ^ 1);
  }
  for (int64_t i = start; i <= d; i++) {
    const int64_t ix = int32_t(x >> 32), iy = int32_t(y >> 32),
                  iz = int32_t(z >> 32);
    res += vertical ? GrVLineCpp(dc, ix, iy - lo, iy + hi, iz, iz)
                    : GrHLineCpp(dc, ix - lo, ix + hi, iy, iz, iz);
    x += dx;
    y += dy;
    z += dz;
  }
  x -= dx;
  y -= dy;
  z -= dz;
  return res + cap(first ^ 1);
}

extern "C" int64_t GrLineFat3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                                 int64_t x2, int64_t y2, int64_t z2,
                                 int64_t width, int64_t start)
{
  return GrLineFat3(dc, {x1, y1, z1}, {x2, y2, z2}, width, start);
}

static bool GrLine3Pass(CDC *dc, CD3I64 p1, CD3I64 p2, int64_t step,
                        int64_t start)
{
  if (step != 1 || dc->brush)
    return Line(dc, p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, GrPlot3Cpp, step,
                start);
  if (!start && dc->thick < 2 && !dc->depth_buf) {
    // The thin 3D path ignores Z after transformation, just like GrLine.
    const auto solid = GrLineSolidCpp(dc, p1.x, p1.y, p2.x, p2.y, step, start);
    if (solid >= 0)
      return solid;
    return DCClipLine(dc, &p1.x, &p1.y, &p2.x, &p2.y) &&
           Line(dc, p1.x, p1.y, 0, p2.x, p2.y, 0, GrLinePlot0, step, start);
  }
  return GrLineFat3(dc, p1, p2, dc->thick, start) != 0;
}

extern "C" bool GrLine3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                           int64_t x2, int64_t y2, int64_t z2, int64_t step,
                           int64_t start)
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
    res = GrLine3Pass(dc, m1, m2, step, start);
  }
  if (!was_symmetry || !(dc->flags & DCF_JUST_MIRROR))
    res |= GrLine3Pass(dc, p1, p2, step, start);
  dc->flags |= was_transform | was_symmetry;
  return res;
}

template<class Draw>
static bool GrProjectedCurve(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                             int64_t xr, int64_t yr, uint64_t rotation, Draw draw)
{
  if (!dc)
    dc = gr.dc;
  if (!(dc->flags & DCF_TRANSFORMATION))
    return draw(dc, cx, cy, cz, xr, yr, rotation);

  dc->flags &= ~DCF_TRANSFORMATION;
  CD3I64 center{cx, cy, cz}, origin{};
  DCTransformPoint(*dc, center);
  DCTransformPoint(*dc, origin);
  auto c = F64CosBits(rotation), s = F64SinBits(rotation);
  xr = uint64_t(xr) << 16;
  yr = uint64_t(yr) << 16;
  auto mul = [](int64_t radius, uint64_t angle) {
    return F64ToI64(F64MulBits(F64FromI64(radius), angle), 0x0C00);
  };
  CD3I64 p1{mul(xr, c), mul(xr, s), 0}, p2{-mul(yr, s), mul(yr, c), 0};
  auto polar = [&](CD3I64 p, uint64_t &mag, uint64_t &arg) {
    DCTransformPoint(*dc, p);
    auto x = F64FromI64(uint64_t(p.x) - origin.x);
    auto y = F64FromI64(uint64_t(p.y) - origin.y);
    mag = F64SqrtBits(F64AddBits(F64MulBits(x, x), F64MulBits(y, y)));
    arg = F64ArgBits(x, y);
  };
  uint64_t m1, arg1, m2, arg2;
  polar(p1, m1, arg1);
  polar(p2, m2, arg2);
  constexpr uint64_t sign = 1ULL << 63;
  m2 = F64MulBits(m2, F64SinBits(F64AddBits(arg2, arg1 ^ sign)) & ~sign);
  auto scale = F64FromI64(0x10000);
  auto res = draw(dc, center.x, center.y, center.z,
                     F64ToI64(F64DivBits(m1, scale), 0x0C00),
                     F64ToI64(F64DivBits(m2, scale), 0x0C00), arg1 ^ sign);
  dc->flags |= DCF_TRANSFORMATION;
  return res;
}

extern "C" int64_t GrPutCharCpp(CDC *dc, int64_t x, int64_t y, uint8_t ch);

extern "C" bool GrPutChar3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              uint8_t ch)
{
  if (!dc)
    dc = gr.dc;
  CD3I64 p{x, y, z};
  if (dc->flags & DCF_TRANSFORMATION)
    DCTransformPoint(*dc, p);
  return GrPutCharCpp(dc, p.x, p.y, ch) != 0;
}

extern "C" int64_t GrPrint3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                               const char *fmt, int64_t argc,
                               const uint64_t *argv)
{
  if (!dc)
    dc = gr.dc;
  auto *buf = StrPrintJoin(nullptr, fmt, argc, argv);
  CD3I64 p{x, y, z};
  if (dc->flags & DCF_TRANSFORMATION)
    DCTransformPoint(*dc, p);
  auto res = GrPutS(dc, p.x, p.y, buf);
  Free(buf);
  return res;
}

extern "C" int64_t GrVPrint3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                                const char *fmt, int64_t argc,
                                const uint64_t *argv)
{
  if (!dc)
    dc = gr.dc;
  auto *buf = StrPrintJoin(nullptr, fmt, argc, argv);
  CD3I64 p{x, y, z};
  if (dc->flags & DCF_TRANSFORMATION)
    DCTransformPoint(*dc, p);
  auto res = GrVPutS(dc, p.x, p.y, buf);
  Free(buf);
  return res;
}

extern "C" bool GrEllipse3Cpp(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                              int64_t xr, int64_t yr, uint64_t rotation,
                              int64_t step, uint64_t start, uint64_t length)
{
  return GrProjectedCurve(dc, cx, cy, cz, xr, yr, rotation,
      [=](CDC *d, int64_t x, int64_t y, int64_t z, int64_t rx, int64_t ry,
          uint64_t angle) {
        return Ellipse(d, x, y, z, rx, ry, GrPlot3Cpp, angle, step, start, length);
      });
}

extern "C" bool GrRegPoly3Cpp(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                              int64_t xr, int64_t yr, int64_t sides,
                              uint64_t rotation, int64_t step, uint64_t start,
                              uint64_t length)
{
  return GrProjectedCurve(dc, cx, cy, cz, xr, yr, rotation,
      [=](CDC *d, int64_t x, int64_t y, int64_t z, int64_t rx, int64_t ry,
          uint64_t angle) {
        return RegPoly(d, x, y, z, rx, ry, sides, GrPlot3Cpp, angle, step,
                       start, length);
      });
}

extern "C" bool GrCircle3Cpp(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                             int64_t radius, int64_t step, uint64_t start,
                             uint64_t length)
{
  if (!dc)
    dc = gr.dc;
  if (dc->flags & DCF_TRANSFORMATION)
    return GrEllipse3Cpp(dc, cx, cy, cz, radius, radius, 0, step, start, length);
  return Circle(dc, cx, cy, cz, radius, GrPlot3Cpp, step, start, length);
}

using GrCurveDraw = bool (*)(CDC *, const CD3I32 *, int64_t, bool);

// Keep one transform and reflection pass for all four curve entry points.
[[gnu::noinline]] static bool GrCurve3(CDC *dc, const CD3I32 *ctrl, int64_t cnt,
                                      bool closed, GrCurveDraw draw)
{
  if (!dc)
    dc = gr.dc;
  if (cnt <= 0 || uint64_t(cnt) > INT64_MAX / sizeof(CD3I32))
    return false;
  const auto flags = dc->flags;
  CD3I32 *transformed = nullptr, *reflected = nullptr;
  if (flags & DCF_TRANSFORMATION) {
    transformed = reinterpret_cast<CD3I32 *>(MAllocCpp(cnt * sizeof(CD3I32), nullptr));
    if (!transformed)
      return false;
    for (int64_t i = 0; i < cnt; i++) {
      CD3I64 p{ctrl[i].x, ctrl[i].y, ctrl[i].z};
      DCTransformPoint(*dc, p);
      transformed[i] = {int32_t(p.x), int32_t(p.y), int32_t(p.z)};
    }
    ctrl = transformed;
    dc->flags &= ~DCF_TRANSFORMATION;
  }
  bool res = false;
  // A HolyC transform can change symmetry while it visits the controls.
  if (dc->flags & DCF_SYMMETRY) {
    reflected = reinterpret_cast<CD3I32 *>(MAllocCpp(cnt * sizeof(CD3I32), nullptr));
    if (!reflected) {
      dc->flags = flags;
      Free(transformed);
      return false;
    }
    for (int64_t i = 0; i < cnt; i++) {
      CD3I64 p{ctrl[i].x, ctrl[i].y, ctrl[i].z};
      DCReflectCpp(dc, &p.x, &p.y, &p.z);
      reflected[i] = {int32_t(p.x), int32_t(p.y), int32_t(p.z)};
    }
    dc->flags &= ~DCF_SYMMETRY;
    res = draw(dc, reflected, cnt, closed);
  }
  if (!reflected || !(dc->flags & DCF_JUST_MIRROR))
    res |= draw(dc, ctrl, cnt, closed);
  Free(transformed);
  Free(reflected);
  dc->flags = flags;
  return res;
}

extern "C" bool Gr2Bezier3Cpp(CDC *dc, const CD3I32 *ctrl)
{
  return GrCurve3(dc, ctrl, 3, false, [](CDC *d, const CD3I32 *p, int64_t, bool) {
    return Bezier2(d, p, GrPlot3Cpp);
  });
}

extern "C" bool Gr3Bezier3Cpp(CDC *dc, const CD3I32 *ctrl)
{
  return GrCurve3(dc, ctrl, 4, false, [](CDC *d, const CD3I32 *p, int64_t, bool) {
    return Bezier3(d, p, GrPlot3Cpp);
  });
}

extern "C" int64_t Gr2BSpline3Cpp(CDC *dc, const CD3I32 *ctrl, int64_t cnt,
                                  bool closed)
{
  return GrCurve3(dc, ctrl, cnt, closed,
                  [](CDC *d, const CD3I32 *p, int64_t count, bool loop) {
    return BSpline2(d, p, count, GrPlot3Cpp, loop);
  });
}

extern "C" bool Gr3BSpline3Cpp(CDC *dc, const CD3I32 *ctrl, int64_t cnt,
                               bool closed)
{
  return GrCurve3(dc, ctrl, cnt, closed,
                  [](CDC *d, const CD3I32 *p, int64_t count, bool loop) {
    return BSpline3(d, p, count, GrPlot3Cpp, loop);
  });
}

static int64_t GrBlot3Distance(const CD3I64 &delta)
{
  auto abs_i64 = [](int64_t value) {
    return value < 0 ? -uint64_t(value) : uint64_t(value);
  };
  auto x = abs_i64(delta.x), y = abs_i64(delta.y), z = abs_i64(delta.z);
  auto d = x > y ? x : y;
  if (d < z)
    d = z;
  return d <= INT64_MAX / 2 ? int64_t(d) : 0;
}

static_assert(offsetof(CDC,width)==16 && offsetof(CDC,width_internal)==20 &&
              offsetof(CDC,height)==24 && offsetof(CDC,flags)==28 &&
              offsetof(CDC,win_task)==368 && offsetof(CDC,body)==384 &&
              offsetof(CDC,depth_buf)==392 && DCF_SCRN_BITMAP==0x4000);
static_assert(offsetof(CTask,pix_left)==0xD0 && offsetof(CTask,pix_top)==0xE8 &&
              offsetof(CTask,scroll_x)==0x100 && offsetof(CTask,scroll_y)==0x108);
static_assert(offsetof(CD3I64,x)==0 && offsetof(CD3I64,y)==8);

extern "C" bool GrBlot3Outside(const CDC *dc,const CDC *img,
                                const CD3I64 *p,int64_t radius);

static bool GrBlot3Plain(const CDC &dc,const CDC &img,CColorROPU32 color)
{
  return dc.body && img.body && dc.width > 0 && dc.height > 0 &&
         img.width > 0 && img.height > 0 && dc.width_internal >= dc.width &&
         img.width_internal >= img.width &&
         !(dc.flags &
           (DCF_LOCATE_NEAREST | DCF_RECORD_EXTENTS | DCF_DONT_DRAW)) &&
         (!(dc.flags & DCF_SCRN_BITMAP) ||
          (dc.win_task && dc.width <= GR_WIDTH && dc.height <= GR_HEIGHT)) &&
         !(img.flags & DCF_SCRN_BITMAP) && dc.color.c0.rop == color.c0.rop &&
         (color.c0.rop == ROPB_EQU || color.c0.rop == ROPB_MONO) &&
         !(color.c1.rop & ROPBF_PROBABILITY_DITHER) &&
         __atomic_load_n(&mp_cnt, __ATOMIC_RELAXED) == 1;
}

// GrBlot3 doubles both sampling axes when scaling. For a positive axis-aligned
// projection, each pair of vertical samples lands on one destination pixel.
// The horizontal pair still visits two complete columns in source order.
static bool GrBlot3ScaleWindow(CDC &dc, const CDC &img, const CD3I64 &p,
                               const CD3I64 &dp1, const CD3I64 &dp2, int64_t d1,
                               int64_t d2, uint64_t dw, uint64_t dh,
                               CColorROPU32 old_color)
{
  if (dp1.y || dp2.x || dp1.x != GR_SCALE / 2 || dp2.y != GR_SCALE / 2 ||
      (d1 & 1) || (d2 & 1) || d1 > INT32_MAX || d2 > INT32_MAX)
    return false;
  int64_t x = int32_t(p.x), y = int32_t(p.y);
  if (x + d1 / 2 > INT32_MAX || y + d2 / 2 > INT32_MAX)
    return false;
  auto *task = dc.win_task;
  GrWinCoords(task, x, y);
  int64_t left, top, right, bottom;
  if (!GrClampCpp(&dc, &left, &top, &right, &bottom, 0, 0) || x > right ||
      y > bottom || x < left - d1 / 2 || y < top - d2 / 2)
    return true;
  const auto first_col = x < left ? 2 * (left - x) : 0;
  const auto last_col = x + d1 / 2 > right ? 2 * (right - x) + 1 : d1;
  if (top < y)
    top = y;
  if (bottom > y + d2 / 2)
    bottom = y + d2 / 2;
  const bool on_top =
      (dc.flags & DCF_ON_TOP) || task->next_task == sys_winmgr_task;
  const bool mono = old_color.c0.rop == ROPB_MONO;
  const uint64_t first_row = (top - y) * 2 * dh;
  for (auto j = first_col; j <= last_col; j++) {
    const auto sx = (j * dw) >> 32;
    if (sx >= uint32_t(img.width))
      break;
    const auto col = x + j / 2;
    const auto *src = img.body + sx;
    auto dst = top * dc.width_internal + col;
    auto fy = first_row;
    for (auto row = top; row <= bottom; row++, fy += 2 * dh) {
      const auto sy = fy >> 32;
      if (sy >= uint32_t(img.height))
        break;
      const auto color = src[sy * img.width_internal];
      if ((mono ? color != 0 : color != TRANSPARENT) &&
          (on_top || !IsPixCovered0Cpp(task, col, row)))
        dc.body[dst] = mono ? old_color.c0.color : color;
      dst += dc.width_internal;
    }
  }
  return true;
}

template<bool depth,bool screen=false>
static void GrBlot3PlainWalk(CDC &dc,const CDC &img,const CD3I64 &p,
                             const CD3I64 &dp1,const CD3I64 &dp2,
                             int64_t d1,int64_t d2,uint64_t dw,uint64_t dh,
                             CColorROPU32 old_color)
{
  const bool mono=old_color.c0.rop==ROPB_MONO;
  old_color.c1.rop&=~ROPBF_DITHER;
  const uint32_t w=img.width,h=img.height,dst_w=dc.width,dst_h=dc.height;
  const auto src_stride=int64_t(img.width_internal),dst_stride=int64_t(dc.width_internal);
  auto *pixels=dc.body;
  auto *db=dc.depth_buf;
  // For columns starting on whole rows, each vertical half-step repeats
  // the same pixel. GrBlot3 skips it before reading its color or depth.
  const uint64_t step =
      !dp2.x && !uint32_t(dp1.y) && dp2.y == GR_SCALE / 2 ? 2 : 1;
  dh *= step;
  const auto dx = step * dp2.x, dy = step * dp2.y, dz = step * dp2.z;
  uint64_t x=0,fx=uint64_t(p.x)<<32,fy=uint64_t(p.y)<<32,fz=uint64_t(p.z)<<32;
  // Start with a different coordinate so the first sample is always considered.
  uint32_t last_x=(fx>>32)^1,last_y=fy>>32;
  for (int64_t j=0;j<=d1;j++) {
    const uint32_t sx=x>>32;
    if (sx>=w)
      break; // Only the final source column can reach the exclusive edge.
    const auto *src=img.body+sx;
    uint64_t y=0,x2=fx,y2=fy,z2=fz;
    for (uint64_t i = 0; i <= uint64_t(d2); i += step) {
      const uint32_t nx=x2>>32,ny=y2>>32,sy=y>>32;
      if (nx!=last_x || ny!=last_y) {
        last_x=nx;
        last_y=ny;
        if (sy<h) {
          auto color=src[sy*src_stride];
          if (mono ? color!=0 : color!=TRANSPARENT) {
            if (mono) {
              dc.color=old_color;
              color=old_color.c0.color;
            } else
              dc.color={{color,ROPB_EQU},{0,0}};
            int64_t z=0;
            if constexpr(depth) {
              z=int32_t(z2>>32);
              dc.db_z=z; // Clipping and depth rejection do not suppress this write.
            }
            // Keep the original coordinates for comparison across columns.
            int64_t px = int32_t(nx), py = int32_t(ny);
            bool visible;
            if constexpr (screen)
              visible = GrClipPoint(&dc, px, py);
            else
              visible = nx < dst_w && ny < dst_h;
            if (visible) {
              const auto offset = py * dst_stride + px;
              if constexpr (depth) {
                if (z >= 0 && z <= db[offset]) {
                  db[offset] = z;
                  pixels[offset] = color;
                }
              } else
                pixels[offset] = color;
            }
          }
        }
      }
      x2 += dx;
      y2 += dy;
      if constexpr (depth)
        z2 += dz;
      y+=dh;
    }
    fx+=dp1.x;
    fy+=dp1.y;
    if constexpr(depth) fz+=dp1.z;
    x+=dw;
  }
}

static bool GrBlot3Pass(CDC &dc, CDC &img, const CD3I64 &p1, const CD3I64 &p2,
                        const CD3I64 &p3, CColorROPU32 old_color)
{
  CD3I64 dp1{int64_t(uint64_t(p2.x) - p1.x), int64_t(uint64_t(p2.y) - p1.y),
             int64_t(uint64_t(p2.z) - p1.z)};
  CD3I64 dp2{int64_t(uint64_t(p3.x) - p1.x), int64_t(uint64_t(p3.y) - p1.y),
             int64_t(uint64_t(p3.z) - p1.z)};
  auto d1 = GrBlot3Distance(dp1), d2 = GrBlot3Distance(dp2);
  if (!d1 || !d2)
    return false;
  dc.brush = nullptr;
  if (GrBlot3Outside(&dc,&img,&p1,d1+d2))
    return true;
  // TempleOS doubles both sampling axes when either projected length changes.
  if (d1 != img.width || d2 != img.height) {
    d1 *= 2;
    d2 *= 2;
  }
  auto fixed = [](int64_t value) { return int64_t(uint64_t(value) << 32); };
  dp1 = {fixed(dp1.x) / d1, fixed(dp1.y) / d1, fixed(dp1.z) / d1};
  dp2 = {fixed(dp2.x) / d2, fixed(dp2.y) / d2, fixed(dp2.z) / d2};
  auto dw = fixed(img.width) / d1, dh = fixed(img.height) / d2;
  if (GrBlot3Plain(dc,img,old_color)) {
    if (dc.flags&DCF_SCRN_BITMAP) {
      if (dc.depth_buf)
        GrBlot3PlainWalk<true, true>(dc, img, p1, dp1, dp2, d1, d2, dw, dh,
                                     old_color);
      else if (!GrBlot3ScaleWindow(dc, img, p1, dp1, dp2, d1, d2, dw, dh,
                                   old_color))
        GrBlot3PlainWalk<false, true>(dc, img, p1, dp1, dp2, d1, d2, dw, dh,
                                      old_color);
    } else if (dc.depth_buf)
      GrBlot3PlainWalk<true>(dc,img,p1,dp1,dp2,d1,d2,dw,dh,old_color);
    else
      GrBlot3PlainWalk<false>(dc,img,p1,dp1,dp2,d1,d2,dw,dh,old_color);
    return true;
  }
  // The previous destination pixel carries across columns.
  bool first = true;
  int64_t last_x = 0, last_y = 0;
  uint64_t x = 0, fx = fixed(p1.x), fy = fixed(p1.y), fz = fixed(p1.z);
  for (int64_t j = 0; j <= d1; j++) {
    uint64_t y = 0, x2 = fx, y2 = fy, z2 = fz;
    for (int64_t i = 0; i <= d2; i++) {
      int64_t nx = int32_t(x2 >> 32), ny = int32_t(y2 >> 32);
      if (first || nx != last_x || ny != last_y) {
        auto color=GrPeekCpp(&img,int32_t(x>>32),int32_t(y>>32));
        const bool mono = dc.color.c0.rop == ROPB_MONO;
        if (color >= 0 && (mono ? color != 0 : color != TRANSPARENT)) {
          if (mono) {
            dc.color = old_color;
            dc.color.c1.rop &= ~ROPBF_DITHER;
          } else {
            dc.color = {};
            dc.color.c0.rop = old_color.c0.rop;
            dc.color.c0.color = color;
          }
          if (dc.depth_buf) {
            dc.db_z = int32_t(z2 >> 32);
            GrPlot1(&dc, nx, ny);
          } else
            GrPlotCpp(&dc, nx, ny);
        }
      }
      first = false;
      last_x = nx;
      last_y = ny;
      x2 += dp2.x;
      y2 += dp2.y;
      z2 += dp2.z;
      y += dh;
    }
    fx += dp1.x;
    fy += dp1.y;
    fz += dp1.z;
    x += dw;
  }
  return true;
}

extern "C" int64_t GrFloodFill3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                                   bool not_color)
{
  if (!dc)
    dc = gr.dc;
  auto old_flags = dc->flags;
  CD3I64 p{x, y, z};
  if (dc->flags & DCF_TRANSFORMATION) {
    DCTransformPoint(*dc, p);
    dc->flags &= ~DCF_TRANSFORMATION;
  }
  int64_t res = 0;
  const bool mirror = dc->flags & DCF_SYMMETRY;
  if (mirror) {
    auto reflected = p;
    DCReflectCpp(dc, &reflected.x, &reflected.y, &reflected.z);
    dc->flags &= ~DCF_SYMMETRY;
    res = GrFloodFillCpp(dc, reflected.x, reflected.y, not_color, reflected.z, dc->depth_buf);
  }
  // The non-mirrored pass replaces, rather than adds to, the returned count.
  if (!mirror || !(dc->flags & DCF_JUST_MIRROR))
    res = GrFloodFillCpp(dc, p.x, p.y, not_color, p.z, dc->depth_buf);
  dc->flags = old_flags;
  return res;
}

extern "C" int64_t GrBlot3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                              CDC *img)
{
  if (!dc)
    dc = gr.dc;
  auto old_color = dc->color;
  auto *old_brush = dc->brush;
  int64_t res = 0;
  if (dc->depth_buf || (dc->flags & (DCF_TRANSFORMATION | DCF_SYMMETRY))) {
    CD3I64 p1{x1, y1, z1}, p2{int64_t(uint64_t(x1) + img->width), y1, z1},
        p3{x1, int64_t(uint64_t(y1) + img->height), z1};
    if (dc->flags & DCF_TRANSFORMATION) {
      DCTransformPoint(*dc, p1);
      DCTransformPoint(*dc, p2);
      DCTransformPoint(*dc, p3);
    }
    if (dc->flags & DCF_SYMMETRY) {
      auto a = p1, b = p2, c = p3;
      DCReflectCpp(dc, &a.x, &a.y, &a.z);
      DCReflectCpp(dc, &b.x, &b.y, &b.z);
      DCReflectCpp(dc, &c.x, &c.y, &c.z);
      res = GrBlot3Pass(*dc, *img, a, b, c, old_color);
    }
    if (!(dc->flags & DCF_SYMMETRY) || !(dc->flags & DCF_JUST_MIRROR))
      res |= GrBlot3Pass(*dc, *img, p1, p2, p3, old_color);
  } else
    res = GrBlotCpp(dc, x1, y1, img);
  dc->color = old_color;
  dc->brush = old_brush;
  return res;
}

extern "C" {
uintptr_t gr_blot3_source;
void GrBlot3GuestHC();
}
static uintptr_t gr_transform_source;

void GrBindBlot3Source(CHashFun &blot,CHashFun *transform)
{
  auto *guest=reinterpret_cast<uint8_t *>(GrBlot3GuestHC);
  if (blot.exe_addr!=guest) {
    gr_transform_source=transform ? reinterpret_cast<uintptr_t>(transform->exe_addr) : 0;
    __atomic_store_n(&gr_blot3_source,reinterpret_cast<uintptr_t>(blot.exe_addr),
                     __ATOMIC_RELEASE);
    blot.exe_addr=guest;
  }
}

extern "C" int64_t GrBlot3GuestCpp(CDC *dc,int64_t x,int64_t y,int64_t z,CDC *img)
{
  if (!dc || !img || !GrBlot3Plain(*dc,*img,dc->color) ||
      (dc->flags&DCF_SYMMETRY) || !(dc->depth_buf || (dc->flags&DCF_TRANSFORMATION)))
    return -1;
  if (dc->flags&DCF_TRANSFORMATION) {
    auto fp=reinterpret_cast<uintptr_t>(dc->transform);
    if (fp!=reinterpret_cast<uintptr_t>(DCTransformHC) &&
        (!gr_transform_source || fp!=gr_transform_source))
      return -1;
  }
  return GrBlot3Cpp(dc,x,y,z,img);
}

struct CGrTriPoint
{
  int64_t along, across, z;
};

struct CGrTriEdge
{
  uint64_t across, z;
  int64_t d_across = 0, dz = 0;

  void Step(const CGrTriPoint &from, const CGrTriPoint &to, int64_t count)
  {
    // A difference of 2^31 shifts to I64_MIN in either order. Keep
    // the reference's negative divisor on descending edges.
    const auto &p = count < 0 ? to : from;
    const auto &q = count < 0 ? from : to;
    d_across = count ? int64_t(uint64_t(q.across - p.across) << 32) / count : 0;
    dz = count ? int64_t(uint64_t(q.z - p.z) << 32) / count : 0;
  }

  void Advance(int64_t count)
  {
    across += uint64_t(d_across) * count;
    z += uint64_t(dz) * count;
  }
};

extern "C" int64_t GrFillTri0Cpp(CDC *dc, const CD3I32 *p1, const CD3I32 *p2,
                                 const CD3I32 *p4)
{
  if (!dc)
    dc = gr.dc;
  auto abs = [](int64_t n) { return n < 0 ? -n : n; };
  bool vertical = abs(int64_t(p1->y) - p2->y) + abs(int64_t(p1->y) - p4->y) >
                  abs(int64_t(p1->x) - p2->x) + abs(int64_t(p1->x) - p4->x);
  auto point = [vertical](const CD3I32 &p) -> CGrTriPoint {
    return vertical ? CGrTriPoint{p.x, p.y, p.z} : CGrTriPoint{p.y, p.x, p.z};
  };
  auto a = point(*p1), b = point(*p2), c = point(*p4);
  auto swap = [](CGrTriPoint &p, CGrTriPoint &q) {
    auto temp = p;
    p = q;
    q = temp;
  };
  if (c.across < b.across)
    swap(c, b);
  if (b.across < a.across)
    swap(b, a);
  if (c.along < b.along)
    swap(c, b);

  int64_t min = 0, max = vertical ? dc->width : dc->height;
  if (dc->flags & DCF_SCRN_BITMAP) {
    const auto &win = *dc->win_task;
    int64_t origin = vertical ? uint64_t(win.scroll_x) + win.pix_left
                              : uint64_t(win.scroll_y) + win.pix_top;
    int64_t end = vertical ? win.pix_right : win.pix_bottom;
    if (max > end)
      max = end;
    min -= uint64_t(origin);
    max -= uint64_t(origin);
  }

  CGrTriEdge e1{}, e2{};
  int64_t scan = 0, res = 0;
  auto start = [&](const CGrTriPoint &p) {
    scan = p.along;
    e2 = e1 = {uint64_t(p.across) << 32, uint64_t(p.z) << 32};
  };
  auto advance = [&](int64_t count, int64_t direction) {
    scan += count * direction;
    e1.Advance(count);
    e2.Advance(count);
  };
  auto sweep = [&](int64_t count, int64_t direction) {
    for (int64_t i = 0; i < count; i++) {
      int64_t v1 = int32_t(e1.across >> 32), v2 = int32_t(e2.across >> 32);
      int64_t z1 = int32_t(e1.z >> 32), z2 = int32_t(e2.z >> 32);
      res += vertical ? GrVLineCpp(dc, scan, v1, v2, z1, z2)
                      : GrHLineCpp(dc, v1, v2, scan, z1, z2);
      advance(1, direction);
    }
  };
  auto clip = [&](int64_t &count, int64_t direction, bool first_half) {
    int64_t skip = direction > 0 ? uint64_t(scan) + count - max + 1
                                 : uint64_t(min) - scan + count;
    if (skip > count)
      return false;
    if (skip > 0)
      count -= skip;
    skip = direction > 0 ? uint64_t(min) - scan : uint64_t(scan) - max + 1;
    if (skip > count) {
      if (!first_half)
        return false;
      skip = count;
    }
    if (skip > 0) {
      count -= skip;
      advance(skip, direction);
    }
    return true;
  };

  if (c.along < a.along || b.along > a.along) {
    int64_t direction = 1;
    if (c.along < a.along) {
      direction = -1;
      swap(b, c);
    }
    int64_t count = (b.along - a.along) * direction;
    start(a);
    e1.Step(a, c, c.along - a.along);
    e2.Step(a, b, b.along - a.along);
    if (!clip(count, direction, true))
      return res;
    sweep(count, direction);

    count = (c.along - b.along) * direction;
    if (count) {
      e2.Step(b, c, c.along - b.along);
      if (!clip(count, direction, false))
        return res;
    }
    sweep(count + 1, direction);
  } else {
    // The two opposing sweeps can both draw the row through vertex a.
    if (int64_t count = a.along - b.along) {
      start(b);
      e1.Step(b, a, -count);
      e2.Step(b, c, b.along - c.along);
      if (scan < min) {
        int64_t skip = uint64_t(min) - scan;
        if (skip > count)
          skip = count;
        count -= skip;
        advance(skip, 1);
      }
      int64_t available = uint64_t(max) - scan;
      if (available > 0)
        sweep(count < available ? count + 1 : available, 1);
    }
    if (int64_t count = c.along - a.along) {
      start(c);
      e1.Step(c, a, count);
      e2.Step(c, b, c.along - b.along);
      if (clip(count, -1, false))
        sweep(count + 1, -1);
    }
  }
  return res;
}
