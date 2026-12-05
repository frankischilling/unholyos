#pragma once

#include "../../../Kernel/KernelA.hpp"

struct CFind
{
  char find_text[STR_LEN], replace_text[STR_LEN];
  bool replace, match_case, whole_labels;
  char filemask[STR_LEN];
  bool recurse;
};

static_assert(sizeof(CFind)==436 && offsetof(CFind,replace)==288 &&
              offsetof(CFind,filemask)==291 && offsetof(CFind,recurse)==435);

extern "C" int64_t FindWizCpp();
extern "C" int64_t FindCpp(const char *needle_str,const char *files_find_mask,
                           const char *fu_flags,const char *replace_text);
