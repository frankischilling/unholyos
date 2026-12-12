#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"

extern "C" void TextPrintCpp(CTask *task,int64_t x,int64_t y,int64_t attr,
                              const char *fmt,const uint64_t *args)
{
  auto *buf=StrPrintJoin(nullptr,fmt,args[0],args+1);
  if (buf) {
    TextLenStrCpp(task,x,y,StrLen(buf),uint32_t(attr)<<8,buf);
    Free(buf);
  }
}

extern "C" void TextBorderCpp(CTask *task, int64_t l, int64_t r, int64_t t,
                              int64_t b, uint32_t attr, uint8_t solid)
{
  if (!task)
    task = CurrentTask();
  attr <<= 8;
  // TextBorder adds the Bool byte to each index. Values 2 and 3 also
  // select valid entries in the writable 16-byte character table.
  if (12 + solid >= int(sizeof(text.border_chars)))
    solid = 1;
  auto cell = [&](unsigned index) {
    return attr | text.border_chars[index + solid];
  };
  const int64_t sx = task->scroll_x >> 3, sy = task->scroll_y >> 3;
  const auto x_offset = static_cast<__int128>(task->win_left) + sx;
  const auto y_offset = static_cast<__int128>(task->win_top) + sy;
  const auto x0 = x_offset + l - 1, y0 = y_offset + t - 1;
  const auto x1 = x_offset + r + 1, y1 = y_offset + b + 1;
  // When all four corners pass TextChar's window and screen tests, every
  // cell between them is visible. Keep its corner, row and column order.
  if (l <= r && t <= b && l > -sx && t > -sy && x0 >= 0 && y0 >= 0 &&
      x1 < TEXT_COLS && y1 < GrTextRows() && x1 <= task->win_right &&
      y1 <= task->win_bottom) {
    auto *top_row = gr.text_base + int64_t(y0) * TEXT_COLS + int64_t(x0);
    auto *bottom_row = gr.text_base + int64_t(y1) * TEXT_COLS + int64_t(x0);
    const auto w = int64_t(x1 - x0);
    top_row[0] = cell(6);
    top_row[w] = cell(8);
    bottom_row[0] = cell(10);
    bottom_row[w] = cell(12);
    for (int64_t i = 1; i < w; i++) {
      top_row[i] = cell(2);
      bottom_row[i] = cell(2);
    }
    for (auto *row = top_row + TEXT_COLS; row < bottom_row; row += TEXT_COLS) {
      row[0] = cell(4);
      row[w] = cell(4);
    }
    return;
  }
  auto put = [&](int64_t x, int64_t y, unsigned index) {
    TextCharCpp(task, false, x, y, cell(index));
  };
  const int64_t left = uint64_t(l) - 1, right = uint64_t(r) + 1;
  const int64_t top = uint64_t(t) - 1, bottom = uint64_t(b) + 1;
  put(left, top, 6);
  put(right, top, 8);
  put(left, bottom, 10);
  put(right, bottom, 12);

  // Clip the spans without moving a border onto the edge of the screen.
  for (auto x = x_offset + l < 0 ? -x_offset : l;
       x <= r && x + x_offset < TEXT_COLS; x++) {
    put(x, top, 2);
    put(x, bottom, 2);
  }
  for (auto y = y_offset + t < 0 ? -y_offset : t;
       y <= b && y + y_offset < GrTextRows(); y++) {
    put(left, y, 4);
    put(right, y, 4);
  }
}

extern "C" void TextRectCpp(int64_t l, int64_t r, int64_t t, int64_t b,
                            uint32_t d)
{
  if (l < 0)
    l = 0;
  if (r >= TEXT_COLS)
    r = TEXT_COLS - 1;
  if (t < 0)
    t = 0;
  if (b >= GrTextRows())
    b = GrTextRows() - 1;
  if (l > r || t > b)
    return;
  const auto w = r - l + 1;
  auto *dst=gr.text_base+t*TEXT_COLS+l;
  if (w==TEXT_COLS)
    MemSetU32(dst,d,w*(b-t+1));
  else
    for (;t<=b;t++)
      MemSetU32(gr.text_base+t*TEXT_COLS+l,d,w);
}
