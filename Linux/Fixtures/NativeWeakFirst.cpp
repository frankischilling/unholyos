#include <cstdint>

extern "C" {
__attribute__((weak)) uint64_t WeakChoice() { return 11; }
__attribute__((weak)) uint64_t WeakData=7;
}
