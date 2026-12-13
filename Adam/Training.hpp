#pragma once

#include <stdint.h>

struct CTask;

extern "C" void KeyMapFamily(CTask *task, int64_t scf, uint8_t no_shift,
                             uint8_t shift);
extern "C" void KeyMapCtrlAltFamily(uint8_t no_shift, uint8_t shift);
