#include <cstdint>

extern "C" {
uint64_t WeakChoice();
extern uint64_t WeakData __attribute__((weak));
extern uint64_t WeakMissing __attribute__((weak));
uint64_t WeakAbsent() __attribute__((weak));

uint64_t *volatile WeakAbsolute=&WeakMissing;
uint64_t *volatile WeakAddend=&WeakMissing+1;
uint64_t (*volatile WeakFunction)()=WeakAbsent;
uint64_t *volatile WeakDataPointer=&WeakData;
uint64_t (*volatile WeakChoicePointer)()=WeakChoice;
volatile uint64_t WeakResult;

void WeakRun()
{
  uint64_t checks=0;
  if (!&WeakMissing && !WeakAbsolute) checks|=1;
  if (!WeakAbsent && !WeakFunction) checks|=2;
  if (reinterpret_cast<uintptr_t>(WeakAddend)==8) checks|=4;
  if (&WeakData && WeakDataPointer==&WeakData) checks|=8;
  if (WeakChoicePointer==WeakChoice && WeakChoicePointer()==WeakChoice()) checks|=16;
  WeakResult=WeakChoice()*10000+WeakData*100+checks;
}
}
