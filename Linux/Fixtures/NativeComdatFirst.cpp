#define COMDAT_VALUE 101
#include "NativeComdatShared.hpp"

extern "C" {
uint64_t (*volatile ComdatPtrA)(uint64_t)=ComdatChoice;
uint64_t ComdatA()
{
  CComdatBox box(3);
  return ComdatChoice(5)+box.value;
}
}
