#pragma once

#include "../../../Kernel/KernelB.hpp"

constexpr int64_t PF_ARRAY_CNT=0x100000;

extern "C" {
extern int64_t pf_jiffy_start,pf_jiffy_end;
extern int64_t *pf_array;
extern int64_t pf_cpu,pf_buf_in_ptr,pf_depth,pf_prof_active;
}
