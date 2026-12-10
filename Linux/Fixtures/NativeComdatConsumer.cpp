#include <cstdint>

extern "C" {
uint64_t ComdatA(),ComdatB();
extern uint64_t (*volatile ComdatPtrA)(uint64_t),(*volatile ComdatPtrB)(uint64_t);
volatile uint64_t ComdatResult;

uint64_t ComdatHelper(uint64_t value) { return value*3; }

void ComdatRun()
{
  if (ComdatPtrA==ComdatPtrB)
    ComdatResult=ComdatA()*1000000+ComdatB()*1000+ComdatPtrA(7);
}
}
