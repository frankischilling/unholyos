#pragma once

#include "DolDoc.hpp"

inline constexpr int64_t CH_CTRLA = 1, CH_CTRLB = 2, CH_CTRLC = 3, CH_CTRLD = 4,
                         CH_CTRLF = 6, CH_CTRLG = 7,
                         CH_CTRLI = 9, CH_CTRLK = 11, CH_CTRLL = 12,
                         CH_CTRLM = 13, CH_CTRLO = 15, CH_CTRLP = 16, CH_CTRLR = 18,
                         CH_CTRLS = 19, CH_CTRLT = 20, CH_CTRLU = 21,
                         CH_CTRLV = 22, CH_CTRLW = 23, CH_CTRLX = 24,
                         CH_CTRLY = 25, CH_CTRLZ = 26;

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
