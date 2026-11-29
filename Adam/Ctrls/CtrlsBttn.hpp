#pragma once

#include "../../Kernel/KernelA.hpp"

constexpr int64_t BTTN_BORDER = 2, BTF_DONT_FREE = 1;

struct CCtrlBttnState
{
  int64_t state, num_states, flags;
  const char *state_texts;
  const CColorROPU32 *state_colors;
};

static_assert(sizeof(CCtrlBttnState) == 40 &&
              offsetof(CCtrlBttnState, state) == 0 &&
              offsetof(CCtrlBttnState, num_states) == 8 &&
              offsetof(CCtrlBttnState, flags) == 16 &&
              offsetof(CCtrlBttnState, state_texts) == 24 &&
              offsetof(CCtrlBttnState, state_colors) == 32);
