#pragma once

#include <stdint.h>

constexpr int64_t DF_MODIFIED = 0x01, DF_DONT_MODIFIED = 0x02,
                  DF_REMAINDER_ALL_FILE1 = 0x04, DF_REMAINDER_ALL_FILE2 = 0x08,
                  DF_ABORT_FILE = 0x10, DF_ABORT_ALL_FILES = 0x20,
                  DF_NO_MORE_PMTS_THIS_FILE = 0x40;

extern "C" uint64_t DiffCpp(const char *dst_file, const char *src_file,
                            int64_t *_df_flags);
