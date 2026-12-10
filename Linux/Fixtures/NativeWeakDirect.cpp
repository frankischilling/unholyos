#include <cstdint>

extern "C" {
uint64_t WeakAbsent() __attribute__((weak));
uint64_t WeakDirect() { return WeakAbsent(); }
}
