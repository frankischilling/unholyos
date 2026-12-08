#pragma once

#include <stdint.h>

struct CExeCode;

bool AdamSourceLoad(const char *file,CExeCode **retained_code,int64_t flags=0);
