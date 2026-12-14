#pragma once

#include <stdint.h>

// A device can split a 64-bit read into two transactions. The low word
// belongs to this high word only if the latter stayed put across the read.
constexpr uint64_t HPETRead(auto &counter)
{
  uint32_t high=counter[1];
  for (;;) {
    uint32_t low=counter[0], next=counter[1];
    if (high==next)
      return uint64_t(high)<<32 | low;
    high=next;
  }
}
