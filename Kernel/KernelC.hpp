#pragma once

#include "KernelA.hpp"

extern "C" void HashSrcFileSetCpp(const CCmpCtrl *cc, CHashSrcSym *sym,
                                  int64_t line_offset);

void HashDel(CHash *entry);
extern "C" void HashDelCpp(CHash *entry);

extern "C" void ProgressBarsRstCpp(const char *path);
