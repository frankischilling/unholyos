#pragma once

#include "../../Kernel/KernelB.hpp"

uint64_t FileUtilityFlags(const char *dft, const char *fu_flags);
uint64_t FileEntrySize(const CDirEntry &de, uint64_t flags);
