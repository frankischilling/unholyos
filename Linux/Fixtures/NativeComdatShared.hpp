#pragma once
#include <cstdint>

extern "C" uint64_t ComdatHelper(uint64_t value);

// Deliberately different bodies in the two fixture translation units let
// the test observe which ELF COMDAT definition prevailed.
__attribute__((noinline)) inline uint64_t ComdatChoice(uint64_t value)
{
  return ComdatHelper(value)+COMDAT_VALUE;
}

struct CComdatBox
{
  uint64_t value;
  __attribute__((noinline)) CComdatBox(uint64_t n)
      : value(ComdatHelper(n)+COMDAT_VALUE*2) {}
};
