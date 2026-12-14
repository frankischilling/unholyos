#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"
#include <bit>

void GrNearest(CDC *dc, int64_t x, int64_t y)
{
  uint64_t dx = static_cast<uint64_t>(x) - dc->cur_x;
  uint64_t dy = static_cast<uint64_t>(y) - dc->cur_y;
  int64_t dist = dx * dx + dy * dy;
  if (dist <= dc->nearest_dist)
    dc->nearest_dist = dist;
}

void GrExtents(CDC *dc, int64_t left, int64_t top, int64_t right,
               int64_t bottom)
{
  if (left < dc->min_x)
    dc->min_x = left;
  if (right > dc->max_x)
    dc->max_x = right;
  if (top < dc->min_y)
    dc->min_y = top;
  if (bottom > dc->max_y)
    dc->max_y = bottom;
}

static void GrWritePixel(CDC &dc, uint8_t &dst, CColorROPU16 color)
{
  switch (color.rop) {
  case ROPB_EQU:
  case ROPB_MONO:
    dst = color.color;
    break;
  case ROPB_COLLISION:
    if (dst != TRANSPARENT && dst != dc.bkcolor.c0.color)
      dc.collision_cnt++;
    break;
  case ROPB_XOR:
    dst ^= color.color;
    break;
  }
}

extern "C" uint64_t GrPlot0Cpp(CDC *dc, int64_t x, int64_t y)
{
  if (!dc)
    dc = gr.dc;
  CColorROPU32 color = dc->color;
  if (dc->flags & DCF_LOCATE_NEAREST)
    GrNearest(dc, x, y);
  if (dc->flags & DCF_RECORD_EXTENTS)
    GrExtents(dc, x, y, x, y);
  if ((dc->flags & DCF_DONT_DRAW) || !dc->body)
    return true;

  auto d = dc->width_internal * y + x;
  if (dc->depth_buf) {
    auto &z = dc->depth_buf[d];
    if (dc->db_z < 0 || dc->db_z > z)
      return true;
    z = dc->db_z;
  }

  if ((color.c1.rop & ROPBF_PROBABILITY_DITHER)
          ? RandU16Cpp() < dc->dither_probability_u16
          : (color.c1.rop & ROPBF_DITHER) && ((x ^ y) & 1))
    color.c0.color = color.c1.color;

  GrWritePixel(*dc, dc->body[d], color.c0);
  return true;
}

extern "C" int64_t GrPeek0Cpp(CDC *dc, int64_t x, int64_t y)
{
  if (!dc)
    dc = gr.dc;
  return dc->body ? dc->body[dc->width_internal * y + x] : -1;
}

struct CGrClip
{
  int64_t x, y, w1, h1, w2, h2;
};

static bool GrClipArea(CDC *dc, int64_t x, int64_t y, int64_t w, int64_t h,
                       bool rect, CGrClip &out)
{
  auto right = static_cast<int64_t>(dc->width);
  auto bottom = static_cast<int64_t>(dc->height);
  const bool screen = dc->flags & DCF_SCRN_BITMAP;
  auto *win_task = dc->win_task;
  if (screen) {
    x = static_cast<uint64_t>(x) + win_task->scroll_x;
    y = static_cast<uint64_t>(y) + win_task->scroll_y;
  }
  // Source clipping starts in window coordinates, before applying the origin.
  __int128 w1 = x < 0 ? -static_cast<__int128>(x) : 0;
  __int128 h1 = y < 0 ? -static_cast<__int128>(y) : 0;
  if (screen) {
    x = static_cast<uint64_t>(x) + win_task->pix_left;
    y = static_cast<uint64_t>(y) + win_task->pix_top;
    if (win_task->pix_right < right - 1)
      right = win_task->pix_right + 1;
    if (win_task->pix_bottom < bottom - 1)
      bottom = win_task->pix_bottom + 1;
    if (static_cast<__int128>(x) + w1 < 0)
      w1 = -static_cast<__int128>(x);
    if (static_cast<__int128>(y) + h1 < 0)
      h1 = -static_cast<__int128>(y);
  }
  if (dc->flags & DCF_LOCATE_NEAREST) {
    if (rect && x <= dc->cur_x && static_cast<__int128>(x) + w >= dc->cur_x &&
        y <= dc->cur_y && static_cast<__int128>(y) + h >= dc->cur_y) {
      if (dc->nearest_dist >= 0)
        dc->nearest_dist = 0;
    } else
      GrNearest(dc, static_cast<int64_t>(static_cast<uint64_t>(x) + (w >> 1)),
                static_cast<int64_t>(static_cast<uint64_t>(y) + (h >> 1)));
  }
  __int128 w2 = static_cast<__int128>(right) - x;
  __int128 h2 = static_cast<__int128>(bottom) - y;
  if (w2 > w)
    w2 = w;
  if (h2 > h)
    h2 = h;
  if (w1 >= w2 || h1 >= h2)
    return false;
  out = {x,
         y,
         static_cast<int64_t>(w1),
         static_cast<int64_t>(h1),
         static_cast<int64_t>(w2),
         static_cast<int64_t>(h2)};
  if (dc->flags & DCF_RECORD_EXTENTS)
    GrExtents(dc, x + out.w1, y + out.h1, x + out.w2 - 1, y + out.h2 - 1);
  return true;
}

struct CGrWordSpan
{
  int64_t leading, whole, trailing;
  uint64_t first_keep, last_keep;
};

static CGrWordSpan GrWordSpan(int64_t left, int64_t right)
{
  const auto width = right - left;
  auto leading = (-left) & 7, trailing = right & 7;
  uint64_t first = gr.to_8_bits[0xFF >> leading];
  const uint64_t last = gr.to_8_bits[(0xFF << trailing) & 0xFF];
  if (leading + trailing > width) {
    first |= last;
    leading = width;
    trailing = 0;
  }
  return {leading, (width - leading - trailing) / 8, trailing, first, last};
}

static void GrWriteEdge(uint8_t *dst, uint64_t ink, uint64_t keep,
                        bool xor_pixels)
{
  uint64_t old;
  __builtin_memcpy(&old, dst, 8);
  const auto value =
      xor_pixels ? old ^ (ink & ~keep) : (old & keep) | (ink & ~keep);
  __builtin_memcpy(dst, &value, 8);
}

static uint64_t GrBlotEdge(const CDC &img, int64_t offset)
{
  const int64_t size = int64_t(img.width_internal) * img.height;
  uint64_t sample = 0;
  if (offset >= 0 && offset + 8 <= size)
    __builtin_memcpy(&sample, img.body + offset, 8);
  else
    for (int i = 0; i < 8; i++)
      if (offset + i >= 0 && offset + i < size)
        sample |= uint64_t(img.body[offset + i]) << (8 * i);
  return sample;
}

template <bool Xor>
static inline void GrBlotWord(uint8_t *dst, const uint8_t *src, uint64_t mask)
{
  // Snapshot one word at a time even when the two contexts overlap.
  uint64_t ink;
  __builtin_memcpy(&ink, src, 8);
  ink &= mask;
  if constexpr (Xor) {
    uint64_t old;
    __builtin_memcpy(&old, dst, 8);
    ink ^= old;
  }
  __builtin_memcpy(dst, &ink, 8);
}

template <bool Xor>
static void GrBlotWords(uint8_t *dst, const uint8_t *src, int64_t count,
                        uint64_t mask)
{
  for (; count >= 4; count -= 4, dst += 32, src += 32) {
    GrBlotWord<Xor>(dst, src, mask);
    GrBlotWord<Xor>(dst + 8, src + 8, mask);
    GrBlotWord<Xor>(dst + 16, src + 16, mask);
    GrBlotWord<Xor>(dst + 24, src + 24, mask);
  }
  for (; count; count--, dst += 8, src += 8)
    GrBlotWord<Xor>(dst, src, mask);
}

static void GrBlotOpaque(CDC &dc, const CGrClip &c, const CDC &img)
{
  const int64_t left = c.x + c.w1;
  const auto span = GrWordSpan(left, c.x + c.w2);
  const auto color = dc.color.c0;
  const auto mask =
      color.rop == ROPB_MONO ? gr.to_8_colors[color.color] : ~uint64_t(0);
  const bool xor_pixels = color.rop == ROPB_XOR;
  const auto *win_task =
      (dc.flags & (DCF_SCRN_BITMAP | DCF_ON_TOP)) == DCF_SCRN_BITMAP
          ? dc.win_task
          : nullptr;
  const auto cells = GrTextCells();
  const auto win_z = win_task ? win_task->win_z_num : 0;
  for (int64_t j = c.h1; j < c.h2; j++) {
    const auto row = c.y + j;
    auto cell = (row >> 3) * TEXT_COLS + (left >> 3);
    auto *dst = dc.body + row * dc.width_internal + (left & ~int64_t(7));
    auto offset = j * img.width_internal + c.w1 - (left & 7);
    auto visible = [&](int64_t index) {
      return !win_task || index >= cells || win_z >= gr.win_z_buf[index];
    };
    if (span.leading) {
      if (visible(cell))
        GrWriteEdge(dst, GrBlotEdge(img, offset) & mask, span.first_keep,
                    xor_pixels);
      dst += 8;
      offset += 8;
      cell++;
    }
    if (win_task) {
      for (int64_t i = 0; i < span.whole; i++, offset += 8, dst += 8, cell++)
        if (visible(cell)) {
          if (xor_pixels)
            GrBlotWord<true>(dst, img.body + offset, mask);
          else
            GrBlotWord<false>(dst, img.body + offset, mask);
        }
    } else if (span.whole) {
      if (xor_pixels)
        GrBlotWords<true>(dst, img.body + offset, span.whole, mask);
      else
        GrBlotWords<false>(dst, img.body + offset, span.whole, mask);
      offset += 8 * span.whole;
      dst += 8 * span.whole;
    }
    if (span.trailing && visible(cell))
      GrWriteEdge(dst, GrBlotEdge(img, offset) & mask, span.last_keep,
                  xor_pixels);
  }
}

static bool GrBlotSeparateBodies(const CDC &dc, const CDC &img)
{
  const auto dst=reinterpret_cast<uintptr_t>(dc.body);
  const auto src=reinterpret_cast<uintptr_t>(img.body);
  return dst<src ? src-dst>=uint64_t(dc.width_internal)*dc.height
                 : dst-src>=uint64_t(img.width_internal)*img.height;
}

static void GrBlotTransparent(CDC &dc, const CGrClip &c, const CDC &img)
{
  constexpr uint64_t low=0x7F7F7F7F7F7F7F7F, high=~low;
  const bool mono=dc.color.c0.rop==ROPB_MONO;
  const bool xor_pixels=dc.color.c0.rop==ROPB_XOR;
  const auto *win_task=
      (dc.flags&(DCF_SCRN_BITMAP|DCF_ON_TOP))==DCF_SCRN_BITMAP
          ? dc.win_task : nullptr;
  const auto win_z=win_task ? win_task->win_z_num : 0;
  const auto *win_z_buf=gr.win_z_buf;
  const auto cells=uint64_t(GrTextCells());
  const uint8_t color=dc.color.c0.color;
  const uint64_t color8=uint64_t(color)*0x0101010101010101;
  const auto left=c.x+c.w1, right=c.x+c.w2;
  for (int64_t j=c.h1;j<c.h2;j++) {
    const auto row=c.y+j;
    auto cell=(row>>3)*TEXT_COLS+(left>>3);
    const auto *src=img.body+j*img.width_internal+c.w1;
    auto *dst=dc.body+row*dc.width_internal+left;
    for (auto x=left;x<right;) {
      auto n=8-(x&7);
      if (right-x<n) n=right-x;
      if (!win_task || uint64_t(cell)>=cells ||
          win_z>=win_z_buf[cell]) {
        if (n==8) {
          uint64_t ink;
          __builtin_memcpy(&ink,src,8);
          const uint64_t active=mono ? ink : ~ink;
          // Test each byte for nonzero without a carry between bytes.
          const uint64_t bits=(((active&low)+low)|active)&high;
          const uint64_t paint=(bits>>7)*255;
          if (paint)
            GrWriteEdge(dst,mono ? color8 : ink,~paint,xor_pixels);
        } else {
          for (int64_t i=0;i<n;i++) {
            if (mono ? src[i]!=0 : src[i]!=TRANSPARENT) {
              if (xor_pixels) dst[i]^=src[i];
              else dst[i]=mono ? color : src[i];
            }
          }
        }
      }
      src+=n;
      dst+=n;
      x+=n;
      cell++;
    }
  }
}

extern "C" int64_t GrBlotCpp(CDC *dc, int64_t x, int64_t y, CDC *img)
{
  if (!dc)
    dc = gr.dc;
  CGrClip c;
  if (!GrClipArea(dc, x, y, img->width, img->height, false, c))
    return 0;
  if ((dc->flags & DCF_DONT_DRAW) || !dc->body || !img->body)
    return 1;

  const auto old_color = dc->color;
  auto *db = dc->depth_buf;
  dc->depth_buf = nullptr;
  dc->color.c1.rop &= ~ROPBF_DITHER;
  const auto color = dc->color.c0;
  if ((img->flags & DCF_NO_TRANSPARENTS) &&
      (color.rop == ROPB_EQU || color.rop == ROPB_MONO ||
       color.rop == ROPB_XOR)) {
    GrBlotOpaque(*dc, c, *img);
  } else if ((color.rop==ROPB_EQU || color.rop==ROPB_MONO || color.rop==ROPB_XOR) &&
             !(dc->flags&(DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS)) &&
             !(dc->color.c1.rop&ROPBF_PROBABILITY_DITHER) &&
             GrBlotSeparateBodies(*dc,*img)) {
    GrBlotTransparent(*dc,c,*img);
  } else {
    for (int64_t j = c.h1; j < c.h2; j++) {
      const auto *src = img->body + j * img->width_internal + c.w1;
      auto *dst = dc->body + (j + c.y) * dc->width_internal + c.x + c.w1;
      const int64_t row = j + c.y;
      for (int64_t i = c.w1; i < c.w2;) {
        const int64_t col = i + c.x;
        if (color.rop == ROPB_COLLISION) {
          if (*dst != TRANSPARENT && *dst != dc->bkcolor.c0.color &&
              *src != TRANSPARENT)
            dc->collision_cnt++;
        } else if (GrPixelVisible(dc, col, row, false)) {
          if (color.rop == ROPB_MONO) {
            if (*src)
              GrPlot0Cpp(dc, col, row);
          } else if ((color.rop == ROPB_EQU || color.rop == ROPB_XOR) &&
                     *src != TRANSPARENT) {
            dc->color.c0.color = *src;
            GrPlot0Cpp(dc, col, row);
          }
        }
        src++;
        dst++;
        i++;
      }
    }
  }
  dc->depth_buf = db;
  dc->color = old_color;
  return 1;
}

extern "C" {
void GrBlotHC(), DCDiffHC();
uintptr_t gr_blot_source, dc_diff_source;
}

void GrBindBitmapSource(CHashFun &blot, CHashFun &diff)
{
  // Older compiler modules enter GrInitStart without staging these first.
  auto bind = [](CHashFun &fun, uintptr_t &saved, void (*entry)()) {
    if (fun.exe_addr != reinterpret_cast<uint8_t *>(entry)) {
      __atomic_store_n(&saved, reinterpret_cast<uintptr_t>(fun.exe_addr),
                       __ATOMIC_RELEASE);
      fun.exe_addr = reinterpret_cast<uint8_t *>(entry);
    }
  };
  bind(blot, gr_blot_source, GrBlotHC);
  bind(diff, dc_diff_source, DCDiffHC);
}

static bool GrBlotNative(const CDC &dc, int64_t x, const CDC &img)
{
  if (!dc.body || !img.body || dc.color.c0.rop > ROPB_MONO)
    return false;
  if (dc.color.c0.rop == ROPB_COLLISION)
    return true;
  if (!GrBlotSeparateBodies(dc, img))
    return false;
  if (img.flags & DCF_NO_TRANSPARENTS) {
    if (dc.flags & DCF_SCRN_BITMAP)
      x += uint64_t(dc.win_task->pix_left) + dc.win_task->scroll_x;
    // With a shifted source, caller-supplied edge masks can expose bytes
    // outside the image. The compiled blitter preserves those reads.
    return !(x & 7) && !(img.width_internal & 7) && !(dc.width_internal & 7);
  }
  if (!(dc.flags & DCF_SCRN_BITMAP) || (dc.flags & DCF_ON_TOP))
    return true;
  return !(dc.flags & (DCF_LOCATE_NEAREST | DCF_RECORD_EXTENTS)) &&
         !(dc.color.c1.rop & ROPBF_PROBABILITY_DITHER);
}

extern "C" int64_t GrBlotGuestCpp(CDC *dc, int64_t x, int64_t y, CDC *img)
{
  const auto source = __atomic_load_n(&gr_blot_source, __ATOMIC_ACQUIRE);
  if (!source || (dc && img && GrBlotNative(*dc, x, *img)))
    return GrBlotCpp(dc, x, y, img);
  return CallHolyC4(source, reinterpret_cast<uintptr_t>(dc), x, y,
                    reinterpret_cast<uintptr_t>(img));
}

[[gnu::always_inline]] static constexpr uint64_t GrPlaneBits(uint64_t b)
{
  // Spread the two nibbles separately so bits 0 and 7 cannot carry into
  // each other. Each input bit becomes the low bit of one pixel.
  const auto halves = (b | (b << 28)) & 0x0000000F0000000FULL;
  return (halves * 0x204081) & 0x0101010101010101ULL;
}

static_assert([] {
  for (unsigned b = 0; b < 256; b++)
    for (unsigned i = 0; i < 8; i++)
      if (uint8_t(GrPlaneBits(b) >> (8 * i)) != ((b >> i) & 1))
        return false;
  return true;
}());

static bool GrPlanesSeparate(const uint8_t *dst, int64_t pixels,
                             const uint8_t *src, int64_t bytes)
{
  const auto d = uintptr_t(dst), s = uintptr_t(src);
  return d < s ? s - d >= uint64_t(pixels) : d - s >= uint64_t(bytes);
}

extern "C" uint8_t *GrBitMap4ToBitMap8(uint8_t *dst, const uint8_t *src,
                                       int64_t src_size, int64_t bkcolor)
{
  const int64_t pixels = uint64_t(src_size) * 2, plane = pixels >> 3;
  int64_t k = 0;
  if (pixels >= 8 && GrPlanesSeparate(dst, pixels, src, src_size)) {
    const auto key = uint64_t(bkcolor) * 0x0101010101010101ULL;
    for (int64_t i = 0; i < plane; i++) {
      auto c = GrPlaneBits(src[i]) | (GrPlaneBits(src[i + plane]) << 1) |
               (GrPlaneBits(src[i + plane * 2]) << 2) |
               (GrPlaneBits(src[i + plane * 3]) << 3);
      if (uint64_t(bkcolor) < COLORS_NUM) {
        // The XOR fits in four bits. Adding 0x7F sets the high bit of
        // each nonmatching byte independently.
        const auto match = ~((c ^ key) + 0x7F7F7F7F7F7F7F7FULL);
        c |= ((match >> 7) & 0x0101010101010101ULL) * TRANSPARENT;
      }
      __builtin_memcpy(dst, &c, sizeof(c));
      dst += 8;
    }
    k = plane * 8;
  }
  // Keep the original read and write order for aliased buffers and tails.
  for (; k < pixels; k++) {
    const auto mask = 1U << (k & 7);
    int64_t c = 0;
    for (int64_t i = 0; i < 4; i++)
      if (src[plane * i + (k >> 3)] & mask)
        c |= 1 << i;
    *dst++ = c == bkcolor ? TRANSPARENT : c;
  }
  return dst;
}

extern "C" uint8_t *GrBitMap1ToBitMap8(uint8_t *dst, const uint8_t *src,
                                       int64_t src_size, int64_t bkcolor)
{
  static_assert(COLOR_MONO == TRANSPARENT && TRANSPARENT == 255);
  const int64_t pixels = uint64_t(src_size) * 8;
  if (pixels > 0 && GrPlanesSeparate(dst, pixels, src, src_size)) {
    for (int64_t i = 0; i < (pixels >> 3); i++) {
      const uint64_t c =
          bkcolor ? GrPlaneBits(src[i]) * COLOR_MONO : UINT64_MAX;
      __builtin_memcpy(dst, &c, sizeof(c));
      dst += 8;
    }
  } else {
    for (int64_t k = 0; k < pixels; k++) {
      int64_t c = src[k >> 3] & (1U << (k & 7)) ? COLOR_MONO : 0;
      *dst++ = c == bkcolor ? TRANSPARENT : c;
    }
  }
  return dst;
}

extern "C" CDC *DCExtCpp(CDC *dc,int64_t x1,int64_t y1,int64_t x2,int64_t y2,
                          CTask *task)
{
  if (!dc) dc=gr.dc;
  if (x1>x2) {int64_t i=x1; x1=x2; x2=i;}
  if (y1>y2) {int64_t i=y1; y1=y2; y2=i;}
  if (dc->flags&DCF_SCRN_BITMAP) {
    CTask *win_task=dc->win_task;
    uint64_t x=uint64_t(win_task->pix_left)+win_task->scroll_x;
    uint64_t y=uint64_t(win_task->pix_top)+win_task->scroll_y;
    x1+=x; x2+=x;
    y1+=y; y2+=y;
  }
  CDC *res=DCNewCpp(uint64_t(x2)-x1+1,uint64_t(y2)-y1+1,task,false);
  if (res) {
    DCFillCpp(res,TRANSPARENT);
    GrBlotCpp(res,-uint64_t(x1),-uint64_t(y1),dc);
  }
  return res;
}

static uint64_t GrDiffWord(const uint8_t *base,const uint8_t *update)
{
  // The logical row can start unaligned when the bitmap has padding.
  uint64_t old_pixels,new_pixels;
  __builtin_memcpy(&old_pixels,base,8);
  __builtin_memcpy(&new_pixels,update,8);
  return old_pixels^new_pixels;
}

static int64_t GrDiffFirst(const uint8_t *base,const uint8_t *update,int64_t width)
{
  int64_t i=0;
  for (;i+8<=width;i+=8)
    if (auto diff=GrDiffWord(base+i,update+i))
      return i+std::countr_zero(diff)/8;
  for (;i<width;i++)
    if (base[i]!=update[i])
      break;
  return i;
}

static int64_t GrDiffLast(const uint8_t *base,const uint8_t *update,
                         int64_t first,int64_t end)
{
  while (end-first>=8) {
    end-=8;
    if (auto diff=GrDiffWord(base+end,update+end))
      return end+7-std::countl_zero(diff)/8;
  }
  while (end>first) {
    --end;
    if (base[end]!=update[end])
      return end;
  }
  return first-1;
}

static int64_t GrDiffRows(const uint8_t *base,const uint8_t *update,
                          int64_t width,int64_t height,int64_t step)
{
  int64_t row;
  for (row=0;row<height;row++,base+=step,update+=step) {
    int64_t i=0;
    for (;i+32<=width;i+=32)
      if (GrDiffWord(base+i,update+i) |
          GrDiffWord(base+i+8,update+i+8) |
          GrDiffWord(base+i+16,update+i+16) |
          GrDiffWord(base+i+24,update+i+24))
        return row;
    if (GrDiffFirst(base+i,update+i,width-i)!=width-i)
      break;
  }
  return row;
}

extern "C" CDC *DCDiffCpp(CDC *base,CDC *update)
{
  if (!base || !update || !base->body || !update->body ||
      base->width!=update->width || base->height!=update->height ||
      base->width_internal!=update->width_internal ||
      update->width<=0 || update->height<=0)
    return nullptr;
  const int64_t width=update->width,stride=update->width_internal,
                height=update->height;
  // The reference's vertical scans advance by the logical width, not stride.
  const auto y1=GrDiffRows(base->body,update->body,width,height,width);
  if (y1==height)
    return nullptr;
  const auto bottom=stride*height-width;
  const auto y2=height-1-GrDiffRows(base->body+bottom,update->body+bottom,width,
                                   height-1-y1,-width);
  // GrPeek0 in the reference uses the physical stride for the X bounds.
  int64_t x1=width-1,x2=0;
  for (int64_t y=y1;y<=y2;y++) {
    const auto *row_base=base->body+y*stride;
    const auto *row_update=update->body+y*stride;
    x1=GrDiffFirst(row_base,row_update,x1);
    x2=GrDiffLast(row_base,row_update,x2+1,width);
  }
  if (x2<x1)
    x2=x1; // A difference found only in padding selects the last column.
  CDC *res=DCExtCpp(update,x1,y1,x2,y2,nullptr);
  if (res) {
    res->x0=x1;
    res->y0=y1;
  }
  return res;
}

extern "C" CDC *DCDiffGuestCpp(CDC *base, CDC *update)
{
  const auto source = __atomic_load_n(&dc_diff_source, __ATOMIC_ACQUIRE);
  if (!source ||
      (base && update && base->body && update->body && update->width > 0 &&
       update->height > 0 && base->height == update->height &&
       base->width == update->width &&
       base->width_internal == update->width_internal &&
       update->width_internal >= update->width &&
       !(update->flags & (DCF_SCRN_BITMAP | DCF_NO_TRANSPARENTS))))
    return DCDiffCpp(base, update);
  return reinterpret_cast<CDC *>(
      CallHolyC2(source, reinterpret_cast<uintptr_t>(base),
                 reinterpret_cast<uintptr_t>(update)));
}

static inline void GrGlyphWord(uint8_t *dst, uint64_t mask, uint64_t ink,
                               bool xor_pixels)
{
  uint64_t old;
  __builtin_memcpy(&old, dst, sizeof(old));
  const auto value = xor_pixels ? old ^ mask : old ^ ((old ^ ink) & mask);
  __builtin_memcpy(dst, &value, sizeof(value));
}

extern "C" int64_t GrPutCharCpp(CDC *dc, int64_t x, int64_t y, uint8_t ch)
{
  if (!dc)
    dc = gr.dc;
  constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;
  CGrClip c;
  if (!(dc->flags &
        (DCF_SCRN_BITMAP | DCF_LOCATE_NEAREST | DCF_RECORD_EXTENTS)) &&
      x >= 0 && x <= dc->width - FONT_WIDTH && y >= 0 &&
      y <= dc->height - FONT_HEIGHT)
    c = {x, y, 0, 0, FONT_WIDTH, FONT_HEIGHT};
  else if (!GrClipArea(dc, x, y, FONT_WIDTH, FONT_HEIGHT, false, c))
    return 0;
  if ((dc->flags & DCF_DONT_DRAW) || !dc->body)
    return 1;

  auto color = dc->color.c0;
  const auto *font=reinterpret_cast<const uint8_t *>(text.font);
  const auto glyph = FONT_HEIGHT * ch;
  if (color.rop == ROPB_COLLISION) {
    for (auto i=c.w1;i<c.w2;i++) {
      const auto *dst=dc->body+(c.y+c.h1)*dc->width_internal+c.x+i;
      for (auto j=c.h1;j<c.h2;j++,dst+=dc->width_internal)
        if (*dst!=TRANSPARENT && *dst!=dc->bkcolor.c0.color &&
            (font[glyph+j]&(1U<<i)))
          dc->collision_cnt++;
    }
    return 1;
  }
  const bool xor_pixels=color.rop==ROPB_XOR;
  if (!xor_pixels && color.rop!=ROPB_EQU && color.rop!=ROPB_MONO)
    return 1;
  const uint64_t color_mask=gr.to_8_colors[color.color];
  if (xor_pixels && !color_mask)
    return 1;

  const auto left = c.x + c.w1;
  const auto shift = (-uint64_t(c.x)) & 7;
  const bool check_coverage =
      (dc->flags & DCF_SCRN_BITMAP) && !(dc->flags & DCF_ON_TOP);
  if (!check_coverage && !shift && !c.w1 && c.w2 == FONT_WIDTH) {
    const auto keep = ~gr.to_8_bits[0];
    auto *dst = dc->body + (c.y + c.h1) * dc->width_internal + c.x;
    for (auto j = c.h1; j < c.h2; j++, dst += dc->width_internal) {
      const auto mask = gr.to_8_bits[font[glyph + j]] & keep;
      GrGlyphWord(dst, mask, color_mask, xor_pixels);
    }
    return 1;
  }
  const auto leading_pixels = 8 - (left & 7);
  auto trailing_pixels = (c.x + c.w2) & 7;
  uint64_t leading_mask=gr.to_8_bits[0xFF>>leading_pixels];
  const uint64_t trailing_mask=gr.to_8_bits[(0xFF<<trailing_pixels)&0xFF];
  if (leading_pixels + trailing_pixels > c.w2 - c.w1) {
    leading_mask |= trailing_mask;
    trailing_pixels = 0;
  }
  // The leading cell reads from the preceding font byte when the glyph
  // is unaligned, even when left clipping has advanced into the next cell.
  int64_t src=glyph-bool(shift);
  for (int64_t cell=left;;cell+=8,src++) {
    auto *dst=dc->body+(c.y+c.h1)*dc->width_internal+(cell&~7LL);
    // GrPutChar reads a little-endian word for each row. At the ends of
    // the font, keep the single-byte loads to avoid crossing its bounds.
    if (!check_coverage && src + c.h1 >= 0 &&
        src + c.h2 < int64_t(sizeof(sys_font_std))) {
      for (auto j = c.h1; j < c.h2; j++, dst += dc->width_internal) {
        uint16_t bits;
        __builtin_memcpy(&bits, font + src + j, sizeof(bits));
        const auto mask = gr.to_8_bits[uint8_t(bits >> shift)] & ~leading_mask;
        GrGlyphWord(dst, mask, color_mask, xor_pixels);
      }
    } else {
      for (auto j = c.h1; j < c.h2; j++, dst += dc->width_internal) {
        if (check_coverage && IsPixCovered0Cpp(dc->win_task, cell, c.y + j))
          continue;
        const auto i = src + j;
        const uint16_t bits =
            (i >= 0 ? font[i] : 0) |
            (i < int64_t(sizeof(sys_font_std)) - 1 ? uint16_t(font[i + 1]) << 8
                                                   : 0);
        const auto mask = gr.to_8_bits[(bits >> shift) & 0xFF] & ~leading_mask;
        GrGlyphWord(dst, mask, color_mask, xor_pixels);
      }
    }
    if (!trailing_pixels)
      break;
    trailing_pixels=0;
    leading_mask=trailing_mask;
  }
  return 1;
}

extern "C" int64_t GrPutS(CDC *dc, int64_t x, int64_t y, const char *s)
{
  constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;
  int64_t x0 = x, sx = 0, sy = 0, res = 0;
  while (s && *s) {
    if (*s == '\n') {
      x = x0;
      y = uint64_t(y) + FONT_HEIGHT;
      s++;
    } else if (*s == '\t') {
      constexpr uint64_t tab = 8 * FONT_WIDTH;
      x = uint64_t(x0) +
          ((uint64_t(x) - x0 + FONT_WIDTH + tab - 1) & ~(tab - 1));
      s++;
    } else if (s[0] == '$' && s[1] == 'S' && (s[2] == 'X' || s[2] == 'Y') &&
               s[3] == ',' && s[4] && s[5] && (s[4] != '-' || s[6])) {
      auto &offset = s[2] == 'X' ? sx : sy;
      bool negative = s[4] == '-';
      offset = negative ? '0' - uint8_t(s[5]) : uint8_t(s[4]) - '0';
      s += 6 + negative;
    } else {
      res += GrPutCharCpp(dc, uint64_t(x) + sx, uint64_t(y) + sy, *s++);
      x = uint64_t(x) + FONT_WIDTH;
    }
  }
  return res;
}

extern "C" int64_t GrVPutS(CDC *dc, int64_t x, int64_t y, const char *s)
{
  constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;
  int64_t y0 = y, res = 0;
  while (s && *s) {
    if (*s == '\n') {
      y = y0;
      x = uint64_t(x) + FONT_WIDTH;
      s++;
    } else if (*s == '\t') {
      constexpr uint64_t tab = 8 * FONT_HEIGHT;
      y = uint64_t(y0) +
          ((uint64_t(y) - y0 + FONT_HEIGHT + tab - 1) & ~(tab - 1));
      s++;
    } else if (s[0] == '$' && s[1] == 'S' && (s[2] == 'X' || s[2] == 'Y') &&
               s[3] == ',' && s[4] && s[5] && (s[4] != '-' || s[6])) {
      // GrVPutS consumes offset commands without applying them to glyphs.
      s += 6 + (s[4] == '-');
    } else {
      res += GrPutCharCpp(dc, x, y, *s++);
      y = uint64_t(y) + FONT_HEIGHT;
    }
  }
  return res;
}

extern "C" int64_t GrPrintCpp(CDC *dc, int64_t x, int64_t y, const char *fmt,
                              int64_t argc, const uint64_t *argv)
{
  auto *buf = StrPrintJoin(nullptr, fmt, argc, argv);
  auto res = GrPutS(dc, x, y, buf);
  Free(buf);
  return res;
}

extern "C" int64_t GrVPrintCpp(CDC *dc, int64_t x, int64_t y, const char *fmt,
                               int64_t argc, const uint64_t *argv)
{
  auto *buf = StrPrintJoin(nullptr, fmt, argc, argv);
  auto res = GrVPutS(dc, x, y, buf);
  Free(buf);
  return res;
}

template <bool Xor> static inline void GrRectWord(uint8_t *dst, uint64_t ink)
{
  if constexpr (Xor) {
    uint64_t old;
    __builtin_memcpy(&old, dst, 8);
    ink ^= old;
  }
  __builtin_memcpy(dst, &ink, 8);
}

template <bool Xor>
static int64_t GrRectWords(uint8_t *dst, int64_t count, uint64_t ink,
                           int64_t cell, int64_t end, int win_z)
{
  int64_t i = 0, hidden = 0;
  if (win_z >= 0) {
    for (; i < count && i < end; i++, dst += 8) {
      if (win_z >= gr.win_z_buf[cell + i])
        GrRectWord<Xor>(dst, ink);
      else
        hidden++;
    }
  }
  for (; i + 4 <= count; i += 4, dst += 32) {
    GrRectWord<Xor>(dst, ink);
    GrRectWord<Xor>(dst + 8, ink);
    GrRectWord<Xor>(dst + 16, ink);
    GrRectWord<Xor>(dst + 24, ink);
  }
  for (; i < count; i++, dst += 8)
    GrRectWord<Xor>(dst, ink);
  return (count - hidden) * 8;
}

extern "C" int64_t GrRectCpp(CDC *dc, int64_t x, int64_t y, int64_t w,
                             int64_t h)
{
  if (!dc)
    dc = gr.dc;
  CGrClip c;
  if (!GrClipArea(dc, x, y, w, h, true, c))
    return 0;
  if ((dc->flags & DCF_DONT_DRAW) || !dc->body)
    return 1;

  const auto color = dc->color;
  int64_t res = 0;
  if (color.c0.rop == ROPB_COLLISION) {
    for (int64_t j = c.h1; j < c.h2; j++) {
      const auto *dst = dc->body + (j + c.y) * dc->width_internal + c.x + c.w1;
      for (int64_t i = c.w1; i < c.w2; i++, dst++)
        if (*dst != TRANSPARENT && *dst != dc->bkcolor.c0.color)
          res++;
    }
    dc->collision_cnt += res;
    return res;
  }
  if (color.c0.rop != ROPB_EQU && color.c0.rop != ROPB_XOR &&
      color.c0.rop != ROPB_MONO)
    return 0;

  const int64_t left = c.x + c.w1;
  const auto [leading, whole, trailing, leading_mask, trailing_mask] =
      GrWordSpan(left, c.x + c.w2);
  const bool check_depth =
      (dc->flags & (DCF_SCRN_BITMAP | DCF_ON_TOP)) == DCF_SCRN_BITMAP;
  const int win_z = check_depth ? dc->win_task->win_z_num : -1;
  const bool xor_pixels = color.c0.rop == ROPB_XOR;
  const bool probability = color.c1.rop & ROPBF_PROBABILITY_DITHER;
  const bool dither = !probability && (color.c1.rop & ROPBF_DITHER);
  uint64_t row_colors[2];
  row_colors[0] = row_colors[1] = gr.to_8_colors[color.c0.color];
  if (dither) {
    const uint64_t first = row_colors[0];
    const uint64_t other = gr.to_8_colors[color.c1.color];
    row_colors[0] = (gr.to_8_bits[0x55] & first) | (gr.to_8_bits[0xAA] & other);
    row_colors[1] = (gr.to_8_bits[0x55] & other) | (gr.to_8_bits[0xAA] & first);
  }
  auto random_ink = [&]() {
    return gr.to_8_colors[RandU16Cpp() < dc->dither_probability_u16
                              ? color.c1.color
                              : color.c0.color];
  };
  uint64_t ink = probability ? random_ink() : row_colors[0];
  const auto cells=GrTextCells();
  for (int64_t j = c.h1; j < c.h2; j++) {
    const auto row = j + c.y;
    if (dither)
      ink = row_colors[row & 1];
    auto *dst = dc->body + row * dc->width_internal + (left & ~7LL);
    auto cell = (row >> 3) * TEXT_COLS + (left >> 3);
    if (leading) {
      if (!check_depth || cell >= cells || win_z >= gr.win_z_buf[cell]) {
        GrWriteEdge(dst, ink, leading_mask, xor_pixels);
        res += leading;
      }
      dst += 8;
      cell++;
    }
    res += xor_pixels
               ? GrRectWords<true>(dst, whole, ink, cell, cells - cell, win_z)
               : GrRectWords<false>(dst, whole, ink, cell, cells - cell, win_z);
    cell += whole;
    if (trailing &&
        (!check_depth || cell >= cells || win_z >= gr.win_z_buf[cell])) {
      GrWriteEdge(dst + whole * 8, ink, trailing_mask, xor_pixels);
      res += trailing;
    }
    // The reference consumes a random value even after the last row.
    if (probability)
      ink = random_ink();
  }
  return res;
}

// Rays use window-local coordinates and recheck coverage at character cells.
static bool GrRayStart(CDC *dc, int64_t &x, int64_t &y, int64_t &z)
{
  int64_t x3 = x, y3 = y;
  if (dc->flags & DCF_SCRN_BITMAP) {
    auto *task = dc->win_task;
    x += uint64_t(task->scroll_x);
    y += uint64_t(task->scroll_y);
    z += uint64_t(task->scroll_z);
    x3 = x;
    y3 = y;
    if (x3 < 0 || y3 < 0)
      return false;
    x3 += uint64_t(task->pix_left);
    y3 += uint64_t(task->pix_top);
    if (x3 < 0 || x3 > task->pix_right || y3 < 0 ||
        y3 > task->pix_bottom || !GrPixelVisible(dc, x3, y3, false))
      return false;
  }
  y = y3;
  return dc->body && x3 >= 0 && x3 < dc->width && y3 >= 0 && y3 < dc->height;
}

static bool GrRayX(CDC *dc, int64_t x, int64_t y, bool boundary, int64_t &x3)
{
  x3 = x;
  if (dc->flags & DCF_SCRN_BITMAP) {
    auto *task = dc->win_task;
    if (boundary && x < 0)
      return false;
    x3 += uint64_t(task->pix_left);
    if (boundary && (x3 < 0 || x3 > task->pix_right || x3 >= dc->width ||
                     !GrPixelVisible(dc, x3, y, false)))
      return false;
  } else if (boundary && (x3 < 0 || x3 >= dc->width))
    return false;
  return x3 >= 0 && x3 < dc->width_internal;
}

static uint64_t GrRayWord(const uint8_t *p)
{
  uint64_t word;
  __builtin_memcpy(&word,p,sizeof(word));
  return word;
}

static bool GrRayWordMatches(uint64_t word, uint32_t boundary, bool not_color)
{
  // Both rays compare a byte with the entire CColorROPU32.
  if (boundary > UINT8_MAX)
    return not_color;
  const auto target = uint64_t(boundary) * 0x0101010101010101ULL;
  if (!not_color)
    return word == target;
  return GrRayDiff(word ^ target) == 0x8080808080808080ULL;
}

static bool GrRayCellsAllowed(const CDC *dc)
{
  if (dc->width <= 0 || dc->width > GR_WIDTH ||
      dc->width_internal != ((dc->width + 7) & ~7))
    return false;
  if (dc->flags & DCF_SCRN_BITMAP) {
    auto left = dc->win_task->pix_left;
    if (left < 0 || left >= dc->width || (left & 7))
      return false;
  }
  if (__atomic_load_n(&mp_cnt, __ATOMIC_RELAXED) == 1)
    return true;
  return !(dc->flags & (DCF_SCRN_BITMAP | DCF_ALIAS)) &&
         dc->mem_task == CurrentTask() && dc->win_task == dc->mem_task;
}

// GrRayStart checked the seed. With an aligned window origin the next
// cell starts at the same boundary in window and screen coordinates.
template <bool paint>
static int64_t GrRayCells(CDC *dc, int64_t x, int64_t y, int64_t step)
{
  auto *row = dc->body + y * dc->width_internal;
  const auto target = uint64_t(dc->color2.c0.color) * 0x0101010101010101ULL;
  const bool not_color = dc->flags & DCF_FILL_NOT_COLOR;
  const auto ink = uint64_t(dc->color.c0.color) * 0x0101010101010101ULL;
  int64_t left = 0, right = dc->width - 1, res = 0;
  uint64_t cells = 0;
  uint16_t win_z = 0;
  if (dc->flags & DCF_SCRN_BITMAP) {
    auto *task = dc->win_task;
    left = task->pix_left;
    x += left;
    if (right > task->pix_right)
      right = task->pix_right;
    if (!(dc->flags & DCF_ON_TOP)) {
      cells = GrTextCells();
      win_z = task->win_z_num;
    }
  }
  const auto first = (y >> 3) * TEXT_COLS;
  // Only the leading pixel is clipped. A run can fill the row padding.
  while (x >= left && x <= right) {
    const uint64_t index = first + (x >> 3);
    if (index < cells && win_z < gr.win_z_buf[index])
      break;
    auto *cell = row + (x & ~7);
    const auto offset = x & 7;
    const auto word = GrRayWord(cell);
    if ((step > 0 ? offset == 0 : offset == 7) && !not_color &&
        word == target) {
      if constexpr (paint)
        __builtin_memcpy(cell, &ink, 8);
      res += 8;
      x += step * 8;
      continue;
    }
    uint64_t stop = GrRayDiff(word ^ target);
    if (not_color)
      stop ^= 0x8080808080808080ULL;
    const auto room = step > 0 ? 8 - offset : offset + 1;
    int64_t n = room;
    if (step > 0) {
      if (auto bits = stop >> (offset * 8))
        n = __builtin_ctzll(bits) / 8;
    } else if (auto bits = stop << ((7 - offset) * 8))
      n = __builtin_clzll(bits) / 8;
    if (!n)
      break;
    if constexpr (paint) {
      if (n == 8)
        __builtin_memcpy(cell, &ink, 8);
      else
        __builtin_memset(cell + (step > 0 ? offset : room - n),
                         dc->color.c0.color, n);
    }
    res += n;
    if (n < room)
      break;
    x += step * n;
  }
  return res;
}

int64_t GrRayLenMinus(CDC *dc, int64_t x, int64_t y)
{
  int64_t z = 0, res = 0, x3;
  if (!GrRayStart(dc, x, y, z))
    return 0;
  const auto *dst = dc->body + y * dc->width_internal;
  const bool not_color = dc->flags & DCF_FILL_NOT_COLOR;
  const auto boundary = __builtin_bit_cast(uint32_t, dc->color2);
  if (boundary <= UINT8_MAX && GrRayCellsAllowed(dc))
    return GrRayCells<false>(dc, x, y, -1);
  while (GrRayX(dc, x, y, (x & 7) == 7, x3)) {
    // The reference checks window visibility at the start of each cell.
    if ((x & 7) == 7 && x3 >= 7 &&
        GrRayWordMatches(GrRayWord(dst + x3 - 7), boundary, not_color)) {
      res += 8;
      x -= 8;
    } else if ((dst[x3] != boundary) == not_color) {
      res++;
      x--;
    } else
      break;
  }
  return res;
}

extern "C" void GrProbabilityRay8(uint8_t *pixels, int64_t step,
                                  const uint64_t *probability, uint16_t colors);

int64_t GrRayLen(CDC *dc, int64_t *x1, int64_t y, int64_t z, int32_t *db)
{
  int64_t x = *x1, res = 0, x3;
  if (!GrRayStart(dc, x, y, z))
    return 0;
  const int64_t x2 = x, d = y * dc->width_internal;
  if (!db && !(dc->flags & (DCF_LOCATE_NEAREST | DCF_RECORD_EXTENTS)) &&
      (dc->color.c0.rop == ROPB_EQU || dc->color.c0.rop == ROPB_MONO) &&
      !(dc->color.c1.rop & (ROPBF_DITHER | ROPBF_PROBABILITY_DITHER)) &&
      __builtin_bit_cast(uint32_t, dc->color2) <= UINT8_MAX &&
      GrRayCellsAllowed(dc)) {
    const auto right = GrRayCells<true>(dc, x, y, 1);
    *x1 = x + right - 1;
    if (dc->flags & DCF_SCRN_BITMAP)
      *x1 -= uint64_t(dc->win_task->scroll_x);
    return right + GrRayCells<true>(dc, x - 1, y, -1);
  }
  auto *dst = dc->body + d;
  if (db)
    db += d;
  const auto color = dc->color;
  const bool not_color = dc->flags & DCF_FILL_NOT_COLOR;
  const bool probability = color.c1.rop & ROPBF_PROBABILITY_DITHER;
  const bool nearest = dc->flags & DCF_LOCATE_NEAREST;
  // Clamp the cursor to a cell only when squared distance cannot wrap.
  const bool bounded =
      !nearest ||
      (dc->width_internal <= GR_WIDTH && dc->height <= GR_HEIGHT &&
       dc->cur_x >= GR_WIDTH - INT32_MAX && dc->cur_y >= GR_HEIGHT - INT32_MAX);
  const bool words = !db && bounded &&
                     (color.c0.rop == ROPB_EQU || color.c0.rop == ROPB_MONO ||
                      (color.c0.rop == ROPB_XOR && !probability));
  const auto boundary = __builtin_bit_cast(uint32_t, dc->color2);
  const auto ink = uint64_t(color.c0.color) * 0x0101010101010101ULL;
  const uint64_t alternate = uint64_t(color.c1.color) * 0x0101010101010101ULL;
  constexpr uint64_t odd = 0xFF00FF00FF00FF00;
  const uint64_t dither = (ink & ~odd) | (alternate & odd);
  auto plot = [&](int64_t px) {
    // GrRayLen reads the pixel before the depth write, even when these
    // buffers overlap. A rejected boundary still receives the depth.
    const auto c = dst[px];
    if (db) {
      if (z < 0 || z > db[px])
        return false;
      db[px] = z;
    }
    if ((c != boundary) != not_color)
      return false;
    if (dc->flags & DCF_LOCATE_NEAREST)
      GrNearest(dc, px, y);
    if (dc->flags & DCF_RECORD_EXTENTS)
      GrExtents(dc, px, y, px, y);
    bool alternate = probability
                         ? RandU16Cpp() < dc->dither_probability_u16
                         : (color.c1.rop & ROPBF_DITHER) && ((px ^ y) & 1);
    GrWritePixel(*dc, dst[px],
                 {alternate ? color.c1.color : color.c0.color, color.c0.rop});
    res++;
    return true;
  };
  for (int64_t step = 1; step >= -1; step -= 2) {
    const auto edge = step < 0 ? 7 : 0;
    while (GrRayX(dc, x, y, (x & 7) == edge, x3)) {
      const auto first = x3 - edge;
      if (words && (x & 7) == edge && first >= 0 &&
          first <= dc->width_internal - 8 &&
          GrRayWordMatches(GrRayWord(dst + first), boundary, not_color)) {
        if (nearest) {
          const int64_t cx = dc->cur_x;
          GrNearest(dc,
                    cx < first       ? first
                    : cx > first + 7 ? first + 7
                                     : cx,
                    y);
        }
        if (dc->flags & DCF_RECORD_EXTENTS)
          GrExtents(dc, first, y, first + 7, y);
        if (probability)
          GrProbabilityRay8(dst + x3, step, &dc->dither_probability_u16,
                            color.c0.color | (color.c1.color << 8));
        else {
          auto paint =
              (color.c1.rop & ROPBF_DITHER)
                  ? ((first ^ y) & 1 ? (dither >> 8) | (dither << 56) : dither)
                  : ink;
          if (color.c0.rop == ROPB_XOR)
            paint ^= GrRayWord(dst + first);
          __builtin_memcpy(dst + first, &paint, sizeof(paint));
        }
        res += 8;
        x += 8 * step;
      } else if (plot(x3))
        x += step;
      else
        break;
    }
    if (step > 0) {
      *x1 = x - 1;
      if (dc->flags & DCF_SCRN_BITMAP)
        *x1-=uint64_t(dc->win_task->scroll_x);
      x=x2-1;
    }
  }
  return res;
}

extern "C" int64_t GrProbabilityDepthSpan(uint8_t *pixels,int32_t *depth,
    int64_t count,int64_t stride,uint64_t z,int64_t dz,
    const uint64_t *probability,uint16_t colors);

static int64_t GrSpan(CDC &dc, int64_t first, int64_t last, int64_t across,
                      int64_t z1, int64_t z2, bool vertical)
{
  const bool screen = dc.flags & DCF_SCRN_BITMAP;
  auto *task = dc.win_task;
  if (screen) {
    int64_t scroll = vertical ? task->scroll_y : task->scroll_x;
    first += uint64_t(scroll);
    last += uint64_t(scroll);
    across += uint64_t(vertical ? task->scroll_x : task->scroll_y);
    z1 += uint64_t(task->scroll_z);
    z2 += uint64_t(task->scroll_z);
  }
  if (last < first) {
    auto temp = first;
    first = last;
    last = temp;
    temp = z1;
    z1 = z2;
    z2 = temp;
  }
  if (dc.flags & DCF_RECORD_EXTENTS) {
    if (vertical)
      GrExtents(&dc, across, first, across, last);
    else
      GrExtents(&dc, first, across, last, across);
  }
  if (across < 0 || last < 0)
    return 0;

  int64_t dist = uint64_t(last) - first;
  if (dist < 0)
    return 0;
  int64_t dz = dist ? int64_t((uint64_t(z2) - z1) << 32) / dist : 0;
  uint64_t z = uint64_t(z1) << 32;
  // Advance from the unclipped start in window coordinates.
  if (first < 0) {
    z -= uint64_t(first) * dz;
    first = 0;
  }
  int64_t limit = (vertical ? dc.height : dc.width) - 1;
  int64_t across_limit = (vertical ? dc.width : dc.height) - 1;
  if (screen) {
    int64_t origin = vertical ? task->pix_top : task->pix_left;
    first += uint64_t(origin);
    last += uint64_t(origin);
    across += uint64_t(vertical ? task->pix_left : task->pix_top);
    int64_t edge = vertical ? task->pix_bottom : task->pix_right;
    if (edge < limit)
      limit = edge;
    edge = vertical ? task->pix_right : task->pix_bottom;
    if (edge < across_limit)
      across_limit = edge;
  }
  if (across < 0 || across > across_limit || first > limit || last < 0)
    return 0;
  if (first < 0) {
    z -= uint64_t(first) * dz;
    first = 0;
  }
  if (last > limit)
    last = limit;
  if (first > last)
    return 0;
  if (dc.flags & DCF_LOCATE_NEAREST) {
    int64_t cursor = vertical ? dc.cur_y : dc.cur_x;
    int64_t nearest = cursor < first ? first : cursor > last ? last : cursor;
    GrNearest(&dc, vertical ? across : nearest, vertical ? nearest : across);
  }
  if ((dc.flags & DCF_DONT_DRAW) || !dc.body)
    return 0;

  const auto color = dc.color;
  const bool probability = color.c1.rop & ROPBF_PROBABILITY_DITHER;
  const bool dither = color.c1.rop & ROPBF_DITHER;
  int64_t d = vertical ? first * dc.width_internal + across
                       : across * dc.width_internal + first;
  int64_t stride = vertical ? dc.width_internal : 1;
  int64_t res = 0;
  if (!probability && !dither &&
      (color.c0.rop == ROPB_EQU || color.c0.rop == ROPB_MONO) &&
      (!screen || (dc.flags & DCF_ON_TOP))) {
    for (int64_t along = first; along <= last; along++, d += stride, z += dz) {
      int32_t depth = z >> 32;
      if (depth >= 0 && depth <= dc.depth_buf[d]) {
        dc.depth_buf[d] = depth;
        dc.body[d] = color.c0.color;
        res++;
      }
    }
    return res;
  }
  if (probability && (!screen || (dc.flags & DCF_ON_TOP)) &&
      (color.c0.rop == ROPB_EQU || color.c0.rop == ROPB_MONO)) {
    // Offscreen and on-top meshes need no window coverage checks. The
    // native loop keeps the raster pointers and RNG constants in registers.
    return GrProbabilityDepthSpan(dc.body+d,dc.depth_buf+d,last-first+1,
        stride,z,dz,&dc.dither_probability_u16,
        uint16_t(color.c0.color)|(uint16_t(color.c1.color)<<8));
  }
  bool alternate = probability ? RandU16Cpp() < dc.dither_probability_u16
                               : dither && ((first ^ across) & 1);
  auto visible = [&](int64_t along) {
    return !screen || (dc.flags & DCF_ON_TOP) ||
           task->next_task == sys_winmgr_task ||
           !IsPixCovered0Cpp(task, vertical ? across : along,
                             vertical ? along : across);
  };
  if (!probability && !dither &&
      (color.c0.rop == ROPB_EQU || color.c0.rop == ROPB_MONO)) {
    // The reference checks coverage only at the first pixel and at cell
    // boundaries. Skip covered cells while advancing the same depth slope.
    for (int64_t along=first;along<=last;) {
      const auto end=last<(along|7) ? last : (along|7);
      const auto count=end-along+1;
      if (visible(along)) {
        auto *depth=dc.depth_buf+d;
        auto *pixels=dc.body+d;
        for (int64_t i=0,n=0;n<count;n++,i+=stride,z+=dz) {
          const int32_t value=z>>32;
          if (value>=0 && value<=depth[i]) {
            depth[i]=value;
            pixels[i]=color.c0.color;
            res++;
          }
        }
      } else
        z+=uint64_t(dz)*count;
      d+=count*stride;
      along+=count;
    }
    return res;
  }
  bool char_clear = visible(first);
  for (int64_t along = first; along <= last; along++, d += stride, z += dz) {
    if (along != first && !(along & 7))
      char_clear = visible(along);
    int32_t depth = z >> 32;
    if (char_clear && depth >= 0 && depth <= dc.depth_buf[d]) {
      dc.depth_buf[d] = depth;
      GrWritePixel(dc, dc.body[d],
                   {alternate ? color.c1.color : color.c0.color, color.c0.rop});
      res++;
    }
    // The reference samples after every position, even a rejected pixel.
    alternate = probability ? RandU16Cpp() < dc.dither_probability_u16
                            : dither && !alternate;
  }
  return res;
}

extern "C" int64_t GrHLineCpp(CDC *dc, int64_t x1, int64_t x2, int64_t y,
                              int64_t z1, int64_t z2)
{
  if (!dc)
    dc = gr.dc;
  if (dc->depth_buf)
    return GrSpan(*dc, x1, x2, y, z1, z2, false);
  return x1 <= x2 ? GrRectCpp(dc, x1, y, uint64_t(x2) - x1 + 1, 1)
                  : GrRectCpp(dc, x2, y, uint64_t(x1) - x2 + 1, 1);
}

extern "C" int64_t GrVLineCpp(CDC *dc, int64_t x, int64_t y1, int64_t y2,
                              int64_t z1, int64_t z2)
{
  if (!dc)
    dc = gr.dc;
  if (dc->depth_buf)
    return GrSpan(*dc, y1, y2, x, z1, z2, true);
  return y1 <= y2 ? GrRectCpp(dc, x, y1, 1, uint64_t(y2) - y1 + 1)
                  : GrRectCpp(dc, x, y2, 1, uint64_t(y1) - y2 + 1);
}
