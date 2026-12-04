#pragma once

#include "DolDoc.hpp"

inline constexpr int64_t CH_CTRLA = 1, CH_CTRLC = 3, CH_CTRLF = 6, CH_CTRLG = 7,
                         CH_CTRLL = 12, CH_CTRLM = 13, CH_CTRLR = 18,
                         CH_CTRLS = 19, CH_CTRLT = 20, CH_CTRLV = 22, CH_CTRLX = 24;

inline bool DocACKey(int64_t ch, int64_t sc)
{
  auto key = uint8_t(sc);
  return !ch && (sc & (SCF_CTRL | SCF_ALT)) == SCF_CTRL && SC_F1 <= key &&
         key <= SC_F10;
}

inline bool DocACDigit(int64_t ch, int64_t sc)
{
  return '0' <= ch && ch <= '9' && (sc & (SCF_CTRL | SCF_ALT)) == SCF_CTRL;
}

extern "C" void DocKeyCommandCpp(int64_t ch, int64_t sc);
extern "C" void DocPlainToggleCpp(CDoc *doc, bool entry);
extern "C" char *DocPickNameCpp(bool directory);
