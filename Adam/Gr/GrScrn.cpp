#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "GrGlbls.hpp"
#include "../Ctrls/CtrlsA.hpp"
#include "../AMathODE.hpp"

uintptr_t ode_update;
COdeF64 *ode_alloced_factor_ptr;
extern "C" uint64_t ClampCpp(uint64_t,uint64_t,uint64_t);

constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;

extern "C" void GrFixZoomScaleCpp()
{
  if (gr.scrn_zoom < 1)
    gr.scrn_zoom = 1;
  if (gr.scrn_zoom > GR_SCRN_ZOOM_MAX)
    gr.scrn_zoom = GR_SCRN_ZOOM_MAX;
  if (gr.scrn_zoom == 1) {
    gr.sx = gr.sy = 0;
    return;
  }
  auto xmax = GR_WIDTH - GR_WIDTH / gr.scrn_zoom;
  auto ymax = GR_HEIGHT - GR_HEIGHT / gr.scrn_zoom;
  gr.sx = (gr.sx < 0 ? 0 : gr.sx > xmax ? xmax : gr.sx) & ~7LL;
  gr.sy = gr.sy < 0 ? 0 : gr.sy > ymax ? ymax : gr.sy;
}

extern "C" void GrScaleZoomCpp(uint64_t scale)
{
  if (!gr.zoomed_dc)
    return;
  auto old = F64FromI64(gr.scrn_zoom);
  gr.scrn_zoom = F64ToI64(F64MulBits(old, scale), 0x0C00);
  GrFixZoomScaleCpp();

  auto ratio = F64DivBits(old, F64FromI64(gr.scrn_zoom));
  ms.scale.x = F64MulBits(ms.scale.x, ratio);
  ms.scale.y = F64MulBits(ms.scale.y, ratio);
  ms.scale.z = F64MulBits(ms.scale.z, ratio);
  auto offset = [ratio](int64_t pos, int64_t old_offset) {
    constexpr uint64_t sign = uint64_t{1} << 63;
    auto delta = F64MulBits(F64FromI64(uint64_t(pos) - old_offset), ratio);
    return F64ToI64(F64AddBits(F64FromI64(pos), delta ^ sign), 0x0C00);
  };
  ms.offset.x = offset(ms.pos.x, ms.offset.x);
  ms.offset.y = offset(ms.pos.y, ms.offset.y);
  ms.offset.z = offset(ms.pos.z, ms.offset.z);
  gr.sx = ms.pos.x - (gr.zoomed_dc->width >> 1) / gr.scrn_zoom;
  gr.sy = ms.pos.y - (gr.zoomed_dc->height >> 1) / gr.scrn_zoom;
  GrFixZoomScaleCpp();
}

extern "C" void GrZoomInScrnCpp()
{
  GrFixZoomScaleCpp();
  auto zoom = gr.scrn_zoom;
  auto stride = gr.zoomed_dc->width_internal >> 3;
  auto src_stride = gr.dc1->width_internal >> 3;
  auto cols = (gr.zoomed_dc->width >> 3) / zoom;
  auto height = gr.zoomed_dc->height;
  auto rows = height / zoom;
  auto tail = (height % zoom) * stride;
  auto src_plane_bytes = rows * stride + (height - rows) * src_stride;
  auto *src = gr.dc1->body + (gr.sx >> 3) + gr.sy * src_stride;
  auto *dst = gr.zoomed_dc->body;
  const auto *table = gr.scrn_zoom_tables[zoom];
  for (unsigned plane = 0; plane < 4; plane++)
    dst = GrZoomPlane(dst, src + plane * src_plane_bytes,
                      table, stride, cols, rows, zoom, tail);
}

static uint8_t TextAttr(uint32_t ch, bool blink)
{
  uint8_t attr = ch >> 8;
  if (ch & ATTRF_SEL)
    attr ^= 0xFF;
  static_assert(ATTRF_INVERT == (ATTRF_BLINK << 1));
  const auto swaps = ch ^ (blink ? ch << 1 : 0U);
  if (swaps & ATTRF_INVERT)
    attr = (attr << 4) | (attr >> 4);
  return attr;
}

static bool GrTextBlink()
{
  return (__atomic_load_n(&cnts.jiffies,__ATOMIC_RELAXED)*5/JIFFY_FREQ)&1;
}

struct CTextView
{
  int64_t cols, rows, src_x, src_y, dst_x, dst_y;
};

static CTextView GrTextView()
{
  if (gr.pan_text_x < -7)
    gr.pan_text_x = -7;
  if (gr.pan_text_x > 7)
    gr.pan_text_x = 7;
  if (gr.pan_text_y < -7)
    gr.pan_text_y = -7;
  if (gr.pan_text_y > 7)
    gr.pan_text_y = 7;
  return {TEXT_COLS - (gr.pan_text_x || gr.hide_col),
          GrTextRows() - (gr.pan_text_y || gr.hide_row),
          gr.pan_text_x < 0,
          gr.pan_text_y < 0,
          gr.pan_text_x < 0 ? FONT_WIDTH : 0,
          gr.pan_text_y < 0 ? FONT_HEIGHT : 0};
}

static void GrUpdateTextBG(const CTextView &view, bool blink)
{
  auto stride = gr.dc2->width_internal;
  auto *body = gr.dc2->body;
  const auto left = view.dst_x + gr.pan_text_x;
  const auto top = view.dst_y + gr.pan_text_y;
  if (view.cols != TEXT_COLS || view.rows != TEXT_ROWS) {
    const auto right = left + view.cols * FONT_WIDTH;
    const auto bottom = top + view.rows * FONT_HEIGHT;
    MemSet(body,0,top*stride);
    if (left || right<stride) {
      auto *line=body+top*stride;
      for (auto y=top;y<bottom;y++,line+=stride) {
        MemSet(line,0,left);
        MemSet(line+right,0,stride-right);
      }
    }
    MemSet(body+bottom*stride,0,(gr.dc2->height-bottom)*stride);
  }
  for (int64_t row = 0; row < view.rows; row++) {
    auto *src = gr.text_base + (view.src_y + row) * TEXT_COLS + view.src_x;
    auto *dst = body + (row*FONT_HEIGHT+top)*stride + left;
    static_assert(FONT_WIDTH==8 && FONT_HEIGHT==8);
    static_assert(ATTRF_SEL==(1U<<30) && ATTRF_INVERT==(1U<<29) &&
                  ATTRF_BLINK==(1U<<28));
    GrUpdateTextBGRow(dst,src,view.cols,stride,gr.to_8_colors,blink);
  }
}

static void GrUpdateTextFG(const CTextView &view, bool blink)
{
  static_assert(offsetof(CTextGlbls,font)==40 && ATTRF_UNDERLINE==(1U<<31));
  auto stride = gr.dc2->width_internal;
  auto *body = gr.dc2->body;
  auto *end = body + stride * gr.dc2->height - 7 * stride - 8;
  auto pan = (gr.pan_text_x + 32 * gr.pan_text_y) * 0x10000;
  for (int64_t row = 0; row < view.rows; row++) {
    const auto *src =
        gr.text_base + (view.src_y + row) * TEXT_COLS + view.src_x;
    auto *dst = body + (row * FONT_HEIGHT + view.dst_y) * stride + view.dst_x;
    GrUpdateTextFGRow(dst, src, view.cols, stride, pan, blink, body, end);
  }
}

static inline uint64_t GrLoadPixels(const uint8_t *src)
{
  uint64_t pixels;
  __builtin_memcpy(&pixels,src,sizeof(pixels));
  return pixels;
}

static inline __attribute__((always_inline)) void GrOverlayWord(uint8_t *dst,
                                                                uint64_t pixels)
{
  if (pixels == UINT64_MAX)
    return;
  constexpr uint64_t high = 0x8080808080808080ULL, one = 0x0101010101010101ULL;
  // Adding one to each low seven-bit lane carries only at 0x7F.
  const auto carry = ((pixels & ~high) + one) & pixels & high;
  if (carry) {
    const auto mask = (carry >> 7) * 255;
    pixels ^= (GrLoadPixels(dst) ^ pixels) & mask;
  }
  __builtin_memcpy(dst, &pixels, 8);
}

extern "C" void DCBlotColor8Cpp(CDC *dc, CDC *img)
{
  auto len = static_cast<int64_t>(uint64_t(img->width_internal) * img->height);
  if (len <= 0)
    return;
  const uint8_t *src = img->body;
  uint8_t *dst = dc->body;
  // Forward writes can feed later reads, even in the final screen overlay.
  const auto distance =
      reinterpret_cast<uintptr_t>(dst) - reinterpret_cast<uintptr_t>(src);
  const bool overlap = distance && distance < uint64_t(len);
  constexpr uint64_t high = 0x8080808080808080ULL;
  // Skip transparent spans and copy ordinary opaque palette colors together.
  while (!overlap && len >= 32) {
    const auto a = GrLoadPixels(src), b = GrLoadPixels(src + 8);
    const auto c = GrLoadPixels(src + 16), d = GrLoadPixels(src + 24);
    if ((a & b & c & d) != UINT64_MAX) {
      if (!((a | b | c | d) & high)) {
        __builtin_memcpy(dst, &a, 8);
        __builtin_memcpy(dst + 8, &b, 8);
        __builtin_memcpy(dst + 16, &c, 8);
        __builtin_memcpy(dst + 24, &d, 8);
      } else {
        GrOverlayWord(dst, a);
        GrOverlayWord(dst + 8, b);
        GrOverlayWord(dst + 16, c);
        GrOverlayWord(dst + 24, d);
      }
    }
    src += 32;
    dst += 32;
    len -= 32;
  }
  while (len--) {
    if (*src != TRANSPARENT)
      *dst = *src;
    src++;
    dst++;
  }
}

static bool GrTakeVGAFlush()
{
  auto &flags = sys_semas[SEMA_FLUSH_VGA_IMAGE].flags;
  return __atomic_fetch_and(&flags, ~uint64_t{1}, __ATOMIC_RELAXED) & 1;
}

static void GrUpdateTextModeText(bool blink)
{
  auto *dst =
      reinterpret_cast<volatile uint16_t *>(text.vga_text_alias);
  const bool flush = GrTakeVGAFlush();
  const auto cells = GrTextCells();
  for (int64_t i = 0; i < cells; i++) {
    const auto ch = gr.text_base[i];
    uint16_t cell =
        (ch & 0xFF) | (static_cast<uint16_t>(TextAttr(ch, blink) & 0x7F) << 8);
    if (flush || gr.vga_text_cache[i] != cell)
      dst[i] = gr.vga_text_cache[i] = cell;
  }
}

extern "C" void GrUpdateVGAWords(volatile uint64_t *vga, const uint8_t *cache,
                                 const uint16_t *links, unsigned first);

// A VGA map mask can send one word to several color planes at the same address.
constexpr size_t vga_plane_bytes=GR_WIDTH*GR_HEIGHT/8;

static void GrUpdateVGAPlanes(volatile uint64_t *vga,const uint8_t *src,uint8_t *cache)
{
  constexpr unsigned band_words = 320; // 32 scanlines.
  constexpr size_t band_bytes=band_words*sizeof(uint64_t);
  static_assert(vga_plane_bytes%band_bytes==0);
  static_assert(band_words%8==0);
  for (size_t base=0;base<vga_plane_bytes;base+=band_bytes) {
    uint8_t changed[band_words]{};
    bool band_dirty=false;
    for (unsigned p=0;p<4;p++) {
      const auto *plane=src+base+p*vga_plane_bytes;
      auto *image=cache+base+p*vga_plane_bytes;
      const unsigned bit=1U<<p;
      for (unsigned i=0;i<band_words;i+=8) {
        const auto *pixels=plane+i*sizeof(uint64_t);
        auto *dst=image+i*sizeof(uint64_t);
        const auto diff0=GrLoadPixels(pixels)^GrLoadPixels(dst);
        const auto diff1=GrLoadPixels(pixels+8)^GrLoadPixels(dst+8);
        const auto diff2=GrLoadPixels(pixels+16)^GrLoadPixels(dst+16);
        const auto diff3=GrLoadPixels(pixels+24)^GrLoadPixels(dst+24);
        const auto diff4=GrLoadPixels(pixels+32)^GrLoadPixels(dst+32);
        const auto diff5=GrLoadPixels(pixels+40)^GrLoadPixels(dst+40);
        const auto diff6=GrLoadPixels(pixels+48)^GrLoadPixels(dst+48);
        const auto diff7=GrLoadPixels(pixels+56)^GrLoadPixels(dst+56);
        if (!(diff0|diff1|diff2|diff3|diff4|diff5|diff6|diff7))
          continue;
        band_dirty=true;
        for (unsigned j=0;j<8;j++) {
          const auto word=GrLoadPixels(pixels+j*sizeof(uint64_t));
          auto *entry=dst+j*sizeof(uint64_t);
          if (word!=GrLoadPixels(entry)) {
            __builtin_memcpy(entry,&word,sizeof(word));
            changed[i+j]|=bit;
          }
        }
      }
    }
    if (!band_dirty)
      continue;
    uint16_t heads[16]{},links[4][band_words];
    // Each byte is the plane mask for one screen word.
    for (unsigned block=0;block<band_words;block+=8) {
      auto masks=GrLoadPixels(changed+block);
      while (masks) {
        const unsigned shift=__builtin_ctzll(masks)&~7U;
        const unsigned i=block+shift/8;
        unsigned dirty=(masks>>shift)&15;
        masks&=~(uint64_t{15}<<shift);
        const size_t pos=base+i*sizeof(uint64_t);
        while (dirty) {
          unsigned p = __builtin_ctz(dirty), mask = 1U << p;
          const auto word=GrLoadPixels(cache+pos+p*vga_plane_bytes);
          for (unsigned remaining=dirty&(dirty-1);remaining;remaining&=remaining-1) {
            const unsigned q=__builtin_ctz(remaining);
            if (GrLoadPixels(cache+pos+q*vga_plane_bytes)==word)
              mask|=remaining&-remaining;
          }
          dirty &= ~mask;
          // Each list uses its lowest plane's links. Zero marks the end.
          links[p][i] = heads[mask];
          heads[mask] = i + 1;
        }
      }
    }
    for (unsigned mask = 1; mask < 16; mask++) {
      if (!heads[mask])
        continue;
      // One indexed VGA write selects the map mask and its data together.
      OutU16(0x3C4, 2 | mask << 8);
      unsigned p = __builtin_ctz(mask);
      GrUpdateVGAWords(vga + base / sizeof(uint64_t),
                       cache + p * vga_plane_bytes + base, links[p], heads[mask]);
    }
  }
  OutU16(0x3C4, 2 | 8 << 8);
}

extern "C" void GrUpdateVGAGraphicsCpp()
{
  const uint8_t *src = gr.dc1->body;
  if (gr.scrn_zoom != 1) {
    GrZoomInScrnCpp();
    src = gr.zoomed_dc->body;
  }
  auto *cache = gr.scrn_image->body;
  auto words = gr.zoomed_dc->width_internal >> 6;
  const auto uncached = dev.uncached_alias;
  constexpr uintptr_t vga_base=0xA0000,vga_end=0xC0000;
  const auto *aperture = reinterpret_cast<uint8_t *>(uncached+vga_base);
  auto *alias = text.vga_alias;
  const bool flush = GrTakeVGAFlush();
  if (!flush && alias==aperture && words==GR_WIDTH/64 &&
      gr.zoomed_dc->height==GR_HEIGHT) {
    constexpr size_t bytes=4*vga_plane_bytes;
    auto first=reinterpret_cast<uintptr_t>(src);
    auto last=reinterpret_cast<uintptr_t>(cache);
    if (first>last) {
      const auto swap=first;
      first=last;
      last=swap;
    }
    // VGA reads and writes depend on the current plane registers at both aliases.
    // The uncached window can also map the same RAM at a different address.
    if (first>=vga_end && last<=uncached-bytes && last-first>=bytes) {
      GrUpdateVGAPlanes(reinterpret_cast<volatile uint64_t *>(alias),src,cache);
      return;
    }
  }
  // Flushes and buffers outside the grouped RAM path use plane order.
  const auto update_line = flush ? GrUpdateLine64FlushCache : GrUpdateLine64;
  for (unsigned plane = 1; plane < 0x10; plane <<= 1) {
    OutU8(0x3C4, 2);
    OutU8(0x3C5, plane);
    volatile uint8_t *vga = text.vga_alias;
    for (int64_t row = 0; row < gr.zoomed_dc->height; row++)
      update_line(&vga,&src,words,&cache);
  }
}

[[gnu::cold,gnu::noinline]] static void GrTaskUpdateError(const char *msg)
{
  PutS("Exception in WinMgr");
  PutS(msg);
  PutExceptCpp(true);
  SleepCpp(3000);
  VGAFlush();
}

static bool GrUpdateTaskWin(CTask *task)
{
  sys_task_being_scrn_updated = task;
  if (!(task->display_flags & DISPLAYF_NO_BORDER))
    TextBorderCpp(CurrentTask(), task->win_left, task->win_right,
                  task->win_top, task->win_bottom, task->border_attr,
                  task == sys_focus_task);
  TextRectCpp(task->win_left, task->win_right, task->win_top, task->win_bottom,
              static_cast<uint32_t>(task->text_attr) << 8);
  bool drawn = true;
  if (task == sys_winmgr_task) {
    if (gr.fp_wall_paper)
      drawn = CallHolyC1Checked(gr.fp_wall_paper,
                                reinterpret_cast<uintptr_t>(task));
  } else if (!(task->win_inhibit & WIF_SELF_DOC))
    DocUpdateTaskDocs(task);

  if (drawn && TaskValidateCpp(task) && task->draw_it) {
    bool dedicated_page;
    if (auto *dc=DCAliasForDraw(gr.dc2,task,dedicated_page)) {
      uint64_t result;
      drawn = CallHolyC2Checked(reinterpret_cast<uintptr_t>(task->draw_it),
                                reinterpret_cast<uintptr_t>(task),
                                reinterpret_cast<uintptr_t>(dc), &result);
      DCDelForDraw(dc,dedicated_page);
    }
  }
  if (drawn && TaskValidateCpp(task)) {
    CD3I64 saved_scroll;
    WinScrollNullCpp(task, &saved_scroll);
    drawn = DrawCtrls(task);
    WinScrollRestoreCpp(task, &saved_scroll);
  }
  if (!drawn) {
    if (task == CurrentTask() || !TaskValidateCpp(task))
      return false;
    task->display_flags &= ~DISPLAYF_SHOW;
    __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1,
                      __ATOMIC_RELAXED);
    GrTaskUpdateError(": Update Task Win\n");
  }
  sys_task_being_scrn_updated = nullptr;
  return true;
}

extern "C" void GrUpdateTaskODEsCpp(CTask *task)
{
  sys_task_being_scrn_updated=task;
  if (task->next_ode==reinterpret_cast<CMathODE *>(&task->next_ode)) {
    const uint64_t zero=0;
    MemCpy(&task->last_ode_time,&zero,sizeof(zero));
  } else if (!CallHolyC1Checked(ode_update,reinterpret_cast<uintptr_t>(task))) {
    if (TaskValidateCpp(task))
      task->win_inhibit|=WIF_SELF_ODE;
    GrTaskUpdateError(": Update Task ODEs\n");
  }
  sys_task_being_scrn_updated=nullptr;
}

extern "C" void GrUpdateTasksCpp()
{
  if (!sys_winmgr_task)
    return;
  winmgr.ode_time=0;
  if (__atomic_load_n(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags,
                      __ATOMIC_RELAXED) &
      1)
    WinZBufUpdateCpp();
  auto *task = sys_winmgr_task;
  do {
    if (!TaskValidateCpp(task))
      break;
    auto z = task->win_z_num;
    if ((task->display_flags & DISPLAYF_SHOW) &&
        (gr.win_uncovered_bitmap[z >> 4] & (1 << (z & 15))) &&
        !GrUpdateTaskWin(task)) {
      PutExceptCpp(false);
      DbgCpp("Exception in WinMgr",0);
      RethrowHolyC();
    }
    if (!TaskValidateCpp(task))
      break;
    task = task->next_task;
  } while (task != sys_winmgr_task);
  for (int64_t i=0;i<mp_cnt;i++) {
    auto *head=cpu_structs[i].seth_task;
    task=head;
    do {
      if (!TaskValidateCpp(task))
        break;
      GrUpdateTaskODEsCpp(task);
      if (!TaskValidateCpp(task))
        break;
      task=task->next_task;
    } while (task!=head);
  }
  winmgr.last_ode_time=winmgr.ode_time;
  if (F64CompareBits(winmgr.fps,0)>0) {
    uint64_t idle;
    MemCpy(&idle,&CurrentCPU()->idle_factor,sizeof(idle));
    constexpr COdeF64 tenth=0.1,low=0.2,high=0.8,one=1.0;
    const auto target=ClampCpp(F64SubBits(idle,tenth.bits),low.bits,high.bits);
    auto &factor=*ode_alloced_factor_ptr;
    factor.bits=LowPass1Cpp(tenth.bits,factor.bits,target,F64DivBits(one.bits,winmgr.fps));
  }
  sys_task_being_scrn_updated=nullptr;
}

bool GrUpdateScrn()
{
  const bool graphics = SYS_RUN_LEVEL & RLF_VGA;
  if (graphics) {
    auto view = GrTextView();
    GrUpdateTextBG(view,GrTextBlink());
    GrUpdateTextFG(view,GrTextBlink());
  }
  GrUpdateTasksCpp();
  if (graphics)
    DCBlotColor8Cpp(gr.dc2, gr.dc);

  if (sys_winmgr_task && gr.fp_final_scrn_update) {
    if (auto *dc = DCAliasCpp(gr.dc2, CurrentTask())) {
      dc->flags |= DCF_ON_TOP;
      bool drawn = CallHolyC1Checked(gr.fp_final_scrn_update,
                                     reinterpret_cast<uintptr_t>(dc));
      DCDelCpp(dc);
      if (!drawn)
        return false;
    }
  }

  if (!(SYS_RUN_LEVEL & RLF_VGA)) {
    GrUpdateTextModeText(GrTextBlink());
    return true;
  }
  DCBlotColor4(gr.dc1->body, gr.dc2->body, gr.dc_cache->body,
               gr.dc2->height * gr.dc2->width_internal >> 3);
  GrUpdateVGAGraphicsCpp();
  return true;
}

extern "C" void GrUpdateTaskWinCpp(CTask *task)
{
  if (!GrUpdateTaskWin(task))
    sys_task_being_scrn_updated=nullptr;
}

extern "C" void GrUpdateTextBGCpp()
{
  const auto view=GrTextView();
  GrUpdateTextBG(view,GrTextBlink());
}

extern "C" void GrUpdateTextFGCpp()
{
  const auto view=GrTextView();
  GrUpdateTextFG(view,GrTextBlink());
}

extern "C" void GrUpdateTextModeTextCpp()
{
  GrUpdateTextModeText(GrTextBlink());
}

extern "C" void GrUpdateScrnCpp()
{
  if (!GrUpdateScrn())
    RethrowHolyC();
}
