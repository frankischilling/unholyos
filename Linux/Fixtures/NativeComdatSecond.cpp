#define COMDAT_VALUE 202
#include "NativeComdatShared.hpp"

extern "C" {
uint64_t (*volatile ComdatPtrB)(uint64_t)=ComdatChoice;
uint64_t ComdatB()
{
  CComdatBox box(3);
  return ComdatChoice(5)+box.value;
}
}
