#include "KernelB.hpp"
#include "../Adam/Gr/GrGlbls.hpp"

constexpr unsigned BOOT_FONT_HEIGHT = 16;

extern "C" void RawPutChar(int64_t ch)
{
  if (text.raw_col < 0 || text.cols <= 0 || text.rows <= 0)
    return;
  if (!(text.raw_flags & RWF_SHOW_DOLLAR)) {
    if (ch == '$') {
      if (text.raw_flags & RWF_IN_DOLLAR) {
        text.raw_flags &= ~RWF_IN_DOLLAR;
        if (!(text.raw_flags & RWF_LAST_DOLLAR))
          return;
      } else {
        text.raw_flags |= RWF_IN_DOLLAR | RWF_LAST_DOLLAR;
        return;
      }
    }
    text.raw_flags &= ~RWF_LAST_DOLLAR;
    if (text.raw_flags & RWF_IN_DOLLAR)
      return;
  }

  if (ch == '\t' || ch == '\n') {
    const auto columns = ch == '\t' ? 8 : text.cols;
    do {
      const auto before = text.raw_col;
      RawPutChar(' ');
      if (before == text.raw_col)
        break;
    } while (text.raw_col % columns);
    return;
  }
  if (ch == CH_BACKSPACE) {
    if (text.raw_col) {
      --text.raw_col;
      RawPutChar(' ');
      --text.raw_col;
    }
    return;
  }
  if (ch < 0 || uint64_t(ch) >= sizeof(char_bmp_displayable) * 8 ||
      !(char_bmp_displayable[ch / 32] & (uint32_t{1} << (ch & 31))))
    return;

  auto row = text.raw_col / text.cols % text.rows;
  const auto col = text.raw_col % text.cols;
  const bool scroll =
      (text.raw_flags & RWF_SCROLL) && text.raw_col && !row && !col;
  if (!(SYS_RUN_LEVEL & RLF_VGA)) {
    if (!text.vga_text_alias)
      return;
    auto *vga = text.vga_text_alias;
    const auto width = text.cols * 2;
    if (scroll) {
      const auto limit = width * (text.rows - 1);
      MemCpy(vga, vga + width, limit);
      MemSet(vga + limit, 0, width);
      text.raw_col -= text.cols;
      row = text.rows - 1;
    }
    auto *cell =
        reinterpret_cast<volatile uint8_t *>(vga + row * width + col * 2);
    cell[0] = ch;
    cell[1] = WHITE;
  } else {
    if (!text.vga_alias || !text.raw_scrn_image || !text.font)
      return;
    constexpr unsigned font_height = sizeof(*text.font);
    constexpr unsigned row_bytes = GR_WIDTH / 8;
    constexpr unsigned scroll_bytes = row_bytes * font_height;
    constexpr unsigned image_bytes = row_bytes * GR_HEIGHT;

    OutU8(0x3C4, 2);
    OutU8(0x3C5, 0x0F);
    if (scroll) {
      auto *image = text.raw_scrn_image;
      MemCpy(image, image + scroll_bytes, image_bytes - scroll_bytes);
      MemSet(image + image_bytes - scroll_bytes, 0, scroll_bytes);
      MemCpy(text.vga_alias, image, image_bytes);
      text.raw_col -= text.cols;
      row = text.rows - 1;
    }

    const auto flags = GetRFlags();
    asm volatile("cli" ::: "memory");
    const auto offset = row * scroll_bytes + col;
    auto *video = reinterpret_cast<volatile uint8_t *>(text.vga_alias + offset);
    auto *image = text.raw_scrn_image + offset;
    auto glyph = text.font[uint8_t(ch)];
    for (unsigned i = 0; i < font_height; i++, glyph >>= 8) {
      const auto bits = rev_bits_table[uint8_t(glyph)];
      image[i * row_bytes] = bits;
      video[i * row_bytes] = bits;
    }
    SetRFlags(flags);
  }
  ++text.raw_col;
}

extern "C" void VGAFlush()
{
  __atomic_fetch_or(&sys_semas[SEMA_FLUSH_VGA_IMAGE].flags, 1,
                    __ATOMIC_RELAXED);
}

extern "C" void WinDerivedValsUpdate(CTask *task)
{
  if (!task)
    task = CurrentTask();
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  task->win_width = uint64_t(task->win_right) - task->win_left + 1;
  task->win_height = uint64_t(task->win_bottom) - task->win_top + 1;
  task->pix_left = 8 * uint64_t(task->win_left);
  task->pix_right = 8 * (uint64_t(task->win_right) + 1) - 1;
  task->pix_width = uint64_t(task->pix_right) - task->pix_left + 1;
  task->pix_top = 8 * uint64_t(task->win_top);
  task->pix_bottom = 8 * (uint64_t(task->win_bottom) + 1) - 1;
  task->pix_height = uint64_t(task->pix_bottom) - task->pix_top + 1;
  SetRFlags(flags);
}

extern "C" bool WinInside(int64_t x, int64_t y, CTask *task, int64_t border)
{
  if (!task)
    task = CurrentTask();
  if (!TaskValidateCpp(task) || !(task->display_flags & DISPLAYF_SHOW))
    return false;
  if (task->display_flags & DISPLAYF_NO_BORDER)
    border = 0;
  return int64_t(uint64_t(task->pix_left) - border) <= x &&
         x <= int64_t(uint64_t(task->pix_right) + border) &&
         int64_t(uint64_t(task->pix_top) - border) <= y &&
         y <= int64_t(uint64_t(task->pix_bottom) + border);
}

static uint32_t boot_text[TEXT_COLS];

extern "C" void BootTextLayer(CTask *)
{
  MemCpy(gr.text_base, boot_text, sizeof(boot_text));
  MemSet(gr.text_base + TEXT_COLS, 0, (TEXT_ROWS - 1) * sizeof(boot_text));
}

void BootPutS(const char *text)
{
  if (gr.text_base) {
    unsigned col = 0;
    for (; col < TEXT_COLS && text[col]; col++)
      boot_text[col] = (WHITE << 8) | static_cast<uint8_t>(text[col]);
    for (; col < TEXT_COLS; col++)
      boot_text[col] = 0;
    BootTextLayer(nullptr);
    VGAFlush();
    GrUpdateScrn();
    return;
  }
  if (SYS_RUN_LEVEL & RLF_VGA) {
    if (!SYS_FONT_ADDRESS)
      return;

    auto *video =
        reinterpret_cast<volatile uint8_t *>(dev.uncached_alias + 0xA0000);
    const auto *font = reinterpret_cast<const uint8_t *>(SYS_FONT_ADDRESS);
    constexpr unsigned row_bytes = GR_WIDTH / 8;

    OutU8(0x3C4, 2);
    OutU8(0x3C5, 0x0F);
    OutU8(0x3CE, 1);
    OutU8(0x3CF, 0);
    OutU8(0x3CE, 3);
    OutU8(0x3CF, 0);
    OutU8(0x3CE, 8);
    OutU8(0x3CF, 0xFF);
    for (unsigned i = 0; i < row_bytes * GR_HEIGHT; i++)
      video[i] = 0;

    for (unsigned col = 0; col < row_bytes && text[col]; col++) {
      const auto *glyph = font + static_cast<uint8_t>(text[col]) * BOOT_FONT_HEIGHT;
      for (unsigned row = 0; row < BOOT_FONT_HEIGHT; row++)
        video[row * row_bytes + col] = glyph[row];
    }
  } else {
    auto *video =
        reinterpret_cast<volatile uint16_t *>(dev.uncached_alias + 0xB8000);
    for (unsigned col = 0; col < 80 && text[col]; col++)
      video[col] = 0x0700 | static_cast<uint8_t>(text[col]);
  }
}
