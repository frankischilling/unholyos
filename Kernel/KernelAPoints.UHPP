#pragma once

#include <stddef.h>
#include <stdint.h>

struct CD2I64
{
  int64_t x, y;
};

struct CD3I64
{
  int64_t x, y, z;
};

struct CD2
{
  uint64_t x, y; // binary64 bit patterns
};

struct CD3
{
  uint64_t x, y, z;
};

static_assert(sizeof(CD2I64)==16 && offsetof(CD2I64,y)==8 &&
              sizeof(CD2)==16 && offsetof(CD2,y)==8);
static_assert(sizeof(CD3I64)==24 && sizeof(CD3)==24);
