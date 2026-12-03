#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "GrGlbls.hpp"
#include "../Ctrls/CtrlsA.hpp"
#include "../AMathODE.hpp"

extern "C" void ODEsUpdateHC();
extern "C" uint64_t ClampCpp(uint64_t,uint64_t,uint64_t);

constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;

static void GrFixZoomScale()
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
  GrFixZoomScale();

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
  GrFixZoomScale();
}

static void GrZoomInScrn()
{
  GrFixZoomScale();
  auto zoom = gr.scrn_zoom;
  auto stride = gr.zoomed_dc->width_internal >> 3;
  auto src_stride = gr.dc1->width_internal >> 3;
  auto cols = (gr.zoomed_dc->width >> 3) / zoom;
  auto rows = gr.zoomed_dc->height / zoom;
  auto pad = stride - cols * zoom;
  auto tail = (gr.zoomed_dc->height % zoom) * stride;
  auto *src = gr.dc1->body + (gr.sx >> 3) + gr.sy * src_stride;
  auto *dst = gr.zoomed_dc->body;
  const auto *table = gr.scrn_zoom_tables[zoom];
  for (unsigned plane = 0; plane < 4; plane++) {
    for (int64_t row = 0; row < rows; row++) {
      auto *line = dst;
      for (int64_t col = 0; col < cols; col++) {
        auto pixel = src[col];
        for (int64_t i = 0; i < zoom; i++)
          *dst++ = table[pixel + i * 256];
      }
      MemSet(dst, 0, pad);
      dst += pad;
      for (int64_t repeat = 1; repeat < zoom; repeat++) {
        if (stride==GR_WIDTH/8)
          __builtin_memcpy(dst,line,GR_WIDTH/8);
        else
          MemCpy(dst,line,stride);
        dst += stride;
      }
      src += stride;
    }
    MemSet(dst, 0, tail);
    dst += tail;
    src += (gr.zoomed_dc->height - rows) * src_stride;
  }
}

static uint8_t TextAttr(uint32_t ch, bool blink)
{
  uint8_t attr = ch >> 8;
  if (ch & ATTRF_SEL)
    attr ^= 0xFF;
  if (ch & ATTRF_INVERT)
    attr = (attr << 4) | (attr >> 4);
  if ((ch & ATTRF_BLINK) && blink)
    attr = (attr << 4) | (attr >> 4);
  return attr;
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
          TEXT_ROWS - (gr.pan_text_y || gr.hide_row),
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
    for (int64_t col = 0; col < view.cols; col++, dst += FONT_WIDTH) {
      const auto bg=gr.to_8_colors[TextAttr(src[col],blink)>>4];
      static_assert(FONT_HEIGHT==8);
      __builtin_memcpy(dst,&bg,sizeof(bg));
      __builtin_memcpy(dst+stride,&bg,sizeof(bg));
      __builtin_memcpy(dst+2*stride,&bg,sizeof(bg));
      __builtin_memcpy(dst+3*stride,&bg,sizeof(bg));
      __builtin_memcpy(dst+4*stride,&bg,sizeof(bg));
      __builtin_memcpy(dst+5*stride,&bg,sizeof(bg));
      __builtin_memcpy(dst+6*stride,&bg,sizeof(bg));
      __builtin_memcpy(dst+7*stride,&bg,sizeof(bg));
    }
  }
}

static int64_t GrTextDelta(int64_t bits)
{
  auto x = bits & 31;
  auto y = (bits >> 5) & 31;
  if (x & 16)
    x -= 32;
  if (y & 16)
    y -= 32;
  return y * gr.dc2->width_internal + x;
}

static void GrUpdateTextFG(const CTextView &view, bool blink)
{
  auto stride = gr.dc2->width_internal;
  auto end = stride * gr.dc2->height - 7 * stride - 8;
  for (int64_t row = 0; row < view.rows; row++) {
    const auto *src =
        gr.text_base + (view.src_y + row) * TEXT_COLS + view.src_x;
    for (int64_t col = 0; col < view.cols; col++) {
      auto ch = src[col];
      auto bits=text.font[static_cast<uint8_t>(ch)];
      if (ch & ATTRF_UNDERLINE)
        bits |= 0xFF00000000000000ULL;
      if (!bits)
        continue;
      auto offset = (row * FONT_HEIGHT + view.dst_y) * stride +
                    col * FONT_WIDTH + view.dst_x;
      auto shift = ((ch >> 16) & 0x3FF) + gr.pan_text_x + 32 * gr.pan_text_y;
      if (shift) {
        offset += GrTextDelta(shift);
        if (offset < 0 || offset >= end)
          continue;
      }
      GrRopEquU8NoClipping(bits,gr.dc2->body+offset,stride,
                          gr.to_8_colors[TextAttr(ch,blink)&15]);
    }
  }
}

static inline uint64_t GrLoadPixels(const uint8_t *src)
{
  uint64_t pixels;
  __builtin_memcpy(&pixels,src,sizeof(pixels));
  return pixels;
}

static void DCBlotColor8(CDC *dc, const CDC *img)
{
  size_t len = img->width_internal * img->height;
  const uint8_t *src = img->body;
  uint8_t *dst = dc->body;
  // The desktop graphics layer is usually transparent across whole spans.
  while (len>=32) {
    if ((GrLoadPixels(src)&GrLoadPixels(src+8)&GrLoadPixels(src+16)&
         GrLoadPixels(src+24))!=UINT64_MAX) {
      for (unsigned i=0;i<32;i+=8) {
        const auto pixels=GrLoadPixels(src+i);
        // Palette indices have clear high bits. Transparent is 0xFF.
        if (!(pixels&0x8080808080808080ULL))
          __builtin_memcpy(dst+i,&pixels,sizeof(pixels));
        else if (pixels!=UINT64_MAX)
          for (unsigned j=0;j<8;j++)
            if (src[i+j]!=TRANSPARENT)
              dst[i+j]=src[i+j];
      }
    }
    src+=32;
    dst+=32;
    len-=32;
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
      reinterpret_cast<volatile uint16_t *>(dev.uncached_alias + 0xB8000);
  const bool flush = GrTakeVGAFlush();
  const auto cursor =
      WinMsCursorVisible() ? ms.pos_text.x + ms.pos_text.y * TEXT_COLS : -1;
  for (int64_t i = 0; i < TEXT_COLS * 25; i++) {
    auto ch = gr.text_base[i];
    if (i == cursor)
      ch ^= 0x7F00;
    uint16_t cell =
        (ch & 0xFF) | (static_cast<uint16_t>(TextAttr(ch, blink) & 0x7F) << 8);
    if (flush || gr.vga_text_cache[i] != cell)
      dst[i] = gr.vga_text_cache[i] = cell;
  }
}

// A VGA map mask can send one word to several color planes at the same address.
static void GrUpdateVGAPlanes(const uint8_t *src, uint8_t *cache,
                              size_t plane_bytes)
{
  constexpr unsigned band_words = 320; // 32 scanlines, 2.5 KiB of stack links.
  auto *vga =
      reinterpret_cast<volatile uint64_t *>(dev.uncached_alias + 0xA0000);
  for (size_t base = 0; base < plane_bytes;
       base += band_words * sizeof(uint64_t)) {
    const size_t left = (plane_bytes - base) / sizeof(uint64_t);
    const unsigned words = left < band_words ? left : band_words;
    uint16_t heads[16]{}, links[4][band_words];
    for (unsigned i = 0; i < words; i++) {
      const size_t pos = base + i * sizeof(uint64_t);
      const size_t p1 = pos + plane_bytes;
      const size_t p2 = p1 + plane_bytes;
      const size_t p3 = p2 + plane_bytes;
      if (!((GrLoadPixels(src+pos)^GrLoadPixels(cache+pos))|
            (GrLoadPixels(src+p1)^GrLoadPixels(cache+p1))|
            (GrLoadPixels(src+p2)^GrLoadPixels(cache+p2))|
            (GrLoadPixels(src+p3)^GrLoadPixels(cache+p3))))
        continue;
      uint64_t pixels[4];
      unsigned dirty = 0;
      for (unsigned p = 0; p < 4; p++) {
        const size_t offset=pos+p*plane_bytes;
        pixels[p]=GrLoadPixels(src+offset);
        if (pixels[p]!=GrLoadPixels(cache+offset)) {
          __builtin_memcpy(cache+offset,&pixels[p],sizeof(uint64_t));
          dirty |= 1U << p;
        }
      }
      while (dirty) {
        unsigned p = __builtin_ctz(dirty), mask = 1U << p;
        for (unsigned q = p + 1; q < 4; q++)
          if ((dirty & (1U << q)) && pixels[q] == pixels[p])
            mask |= 1U << q;
        dirty &= ~mask;
        // Each list uses its lowest plane's links. Zero marks the end.
        links[p][i] = heads[mask];
        heads[mask] = i + 1;
      }
    }
    for (unsigned mask = 1; mask < 16; mask++) {
      if (!heads[mask])
        continue;
      OutU8(0x3C4, 2);
      OutU8(0x3C5, mask);
      unsigned p = __builtin_ctz(mask);
      for (unsigned n = heads[mask]; n; n = links[p][n - 1]) {
        size_t pos = base + (n - 1) * sizeof(uint64_t);
        auto *word = cache + p * plane_bytes + pos;
        uint64_t reversed = 0;
        for (unsigned b = 0; b < sizeof(reversed); b++)
          reversed |= uint64_t(rev_bits_table[word[b]]) << (b * 8);
        vga[pos / sizeof(reversed)] = reversed;
      }
    }
  }
  OutU8(0x3C4, 2);
  OutU8(0x3C5, 8);
}

static void GrUpdateVGAGraphics()
{
  const uint8_t *src = gr.dc1->body;
  if (gr.scrn_zoom != 1) {
    GrZoomInScrn();
    src = gr.zoomed_dc->body;
  }
  auto *cache = gr.scrn_image->body;
  auto words = gr.zoomed_dc->width_internal >> 6;
  if (!GrTakeVGAFlush()) {
    size_t plane_bytes = 0;
    if (words > 0 && gr.zoomed_dc->height > 0)
      plane_bytes = size_t(words) * sizeof(uint64_t) * gr.zoomed_dc->height;
    GrUpdateVGAPlanes(src, cache, plane_bytes);
    return;
  }
  OutU8(0x3CE, 1);
  OutU8(0x3CF, 0);
  OutU8(0x3CE, 3);
  OutU8(0x3CF, 0);
  OutU8(0x3CE, 8);
  OutU8(0x3CF, 0xFF);
  for (unsigned plane = 1; plane < 0x10; plane <<= 1) {
    OutU8(0x3C4, 2);
    OutU8(0x3C5, plane);
    auto *vga =
        reinterpret_cast<volatile uint8_t *>(dev.uncached_alias + 0xA0000);
    for (int64_t row = 0; row < gr.zoomed_dc->height; row++)
      GrUpdateLine64FlushCache(&vga, &src, words, &cache);
  }
}

static void GrUpdateTaskWin(CTask *task)
{
  sys_task_being_scrn_updated = task;
  if (!(task->display_flags & DISPLAYF_NO_BORDER))
    TextBorderCpp(sys_winmgr_task, task->win_left, task->win_right,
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
    if (auto *dc = DCAliasCpp(gr.dc2, task)) {
      uint64_t result;
      drawn = CallHolyC2Checked(reinterpret_cast<uintptr_t>(task->draw_it),
                                reinterpret_cast<uintptr_t>(task),
                                reinterpret_cast<uintptr_t>(dc), &result);
      DCDelCpp(dc);
    }
  }
  if (drawn && TaskValidateCpp(task)) {
    if (!WinCtrlsCaptured())
      CtrlsUpdate(task);
    CD3I64 saved_scroll;
    WinScrollNullCpp(task, &saved_scroll);
    drawn = DrawCtrls(task);
    WinScrollRestoreCpp(task, &saved_scroll);
  }
  if (!drawn && task != CurrentTask() && TaskValidateCpp(task)) {
    task->display_flags &= ~DISPLAYF_SHOW;
    __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1,
                      __ATOMIC_RELAXED);
    PutS("Exception in WinMgr: Update Task Win\n");
    PutExceptCpp(true);
    SleepCpp(3000);
    VGAFlush();
  }
  sys_task_being_scrn_updated = nullptr;
}

static void GrUpdateTaskODEs(CTask *task)
{
  if (task->next_ode==reinterpret_cast<CMathODE *>(&task->next_ode)) {
    ODEsUpdateCpp(task);
    return;
  }
  sys_task_being_scrn_updated=task;
  if (!CallHolyC1Checked(reinterpret_cast<uintptr_t>(ODEsUpdateHC),
                         reinterpret_cast<uintptr_t>(task))) {
    if (TaskValidateCpp(task))
      task->win_inhibit|=WIF_SELF_ODE;
    PutS("Exception in WinMgr: Update Task ODEs\n");
    PutExceptCpp(true);
    SleepCpp(3000);
    VGAFlush();
  }
  sys_task_being_scrn_updated=nullptr;
}

static void GrUpdateTasks()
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
        (gr.win_uncovered_bitmap[z >> 4] & (1 << (z & 15))))
      GrUpdateTaskWin(task);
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
      GrUpdateTaskODEs(task);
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
    ode_alloced_factor.bits=LowPass1Cpp(tenth.bits,ode_alloced_factor.bits,target,
                                        F64DivBits(one.bits,winmgr.fps));
  }
}

void GrUpdateScrn()
{
  const bool blink =
      (__atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED) * 5 / JIFFY_FREQ) & 1;
  const bool graphics = SYS_RUN_LEVEL & RLF_VGA;
  if (graphics) {
    auto view = GrTextView();
    GrUpdateTextBG(view, blink);
    GrUpdateTextFG(view, blink);
  }
  GrUpdateTasks();
  if (graphics)
    DCBlotColor8(gr.dc2, gr.dc);

  if (sys_winmgr_task && gr.fp_final_scrn_update) {
    if (auto *dc = DCAliasCpp(gr.dc2, CurrentTask())) {
      dc->flags |= DCF_ON_TOP;
      bool drawn = CallHolyC1Checked(gr.fp_final_scrn_update,
                                     reinterpret_cast<uintptr_t>(dc));
      DCDelCpp(dc);
      if (!drawn)
        return;
    }
  }

  if (!graphics) {
    GrUpdateTextModeText(blink);
    return;
  }
  DCBlotColor4(gr.dc1->body, gr.dc2->body, gr.dc_cache->body,
               gr.dc2->height * gr.dc2->width_internal >> 3);
  GrUpdateVGAGraphics();
}
