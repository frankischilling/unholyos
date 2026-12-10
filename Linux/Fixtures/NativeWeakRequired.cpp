#include <cstdint>

extern "C" {
extern uint64_t WeakMissing;
uint64_t *volatile WeakRequired=&WeakMissing;
}
