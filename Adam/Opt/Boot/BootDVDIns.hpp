#pragma once

#include "../../../Kernel/KernelA.hpp"

CDrv &BootInsBuild(uint8_t drv_let);
void BootInsRun(uintptr_t body,uint8_t drv_let);
extern "C" uint64_t BootInsMove(const char *src,const char *dst);
