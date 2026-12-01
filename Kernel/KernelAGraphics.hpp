#pragma once

#include <stddef.h>
#include <stdint.h>

enum : uint8_t
{
  BLACK,BLUE,GREEN,CYAN,RED,PURPLE,BROWN,LTGRAY,
  DKGRAY,LTBLUE,LTGREEN,LTCYAN,LTRED,LTPURPLE,YELLOW,WHITE,
  COLORS_NUM,
};

struct CBGR24
{
  uint8_t b, g, r, pad;
};

static_assert(sizeof(CBGR24) == 4 && offsetof(CBGR24, b) == 0 &&
              offsetof(CBGR24, g) == 1 && offsetof(CBGR24, r) == 2 &&
              offsetof(CBGR24, pad) == 3);

struct CBGR48
{
  uint16_t b,g,r,pad;

  constexpr CBGR48(uint64_t value = 0)
    : b(value), g(value>>16), r(value>>32), pad(value>>48) {}
};

static_assert(sizeof(CBGR48) == 8 && offsetof(CBGR48, b) == 0 &&
              offsetof(CBGR48, g) == 2 && offsetof(CBGR48, r) == 4 &&
              offsetof(CBGR48, pad) == 6);
