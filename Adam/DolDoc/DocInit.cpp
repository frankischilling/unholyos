#include "DolDoc.hpp"

static uint64_t clean_scan_codes[4];

bool DocInit()
{
  if (!LoadDocDefines())
    return false;
  constexpr uint8_t scan_codes[]{
      SC_CURSOR_RIGHT, SC_CURSOR_LEFT, SC_CURSOR_UP, SC_CURSOR_DOWN,
      SC_PAGE_UP, SC_PAGE_DOWN, SC_ALT, SC_CTRL, SC_SHIFT, SC_CAPS,
      SC_NUM, SC_SCROLL, SC_HOME, SC_END, SC_GUI, SC_BACKSPACE};
  for (auto sc : scan_codes)
    clean_scan_codes[sc / 64] |= 1ull << (sc % 64);
  return true;
}

bool DocCleanScanCode(uint8_t sc)
{
  return clean_scan_codes[sc / 64] & (1ull << (sc % 64));
}
