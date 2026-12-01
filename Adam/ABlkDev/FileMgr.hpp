#pragma once

#include "../../Kernel/KernelB.hpp"

constexpr int64_t FM_NORMAL = 0, FM_PICK_FILE = 1, FM_PICK_DIR = 2;

extern "C" char *FileMgrCpp(int64_t mode, CTask *mem_task);
