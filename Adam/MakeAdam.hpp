#pragma once

#include <stdint.h>

struct CExeCode;
struct CHashTable;

bool AdamSourceLoad(const char *file,CExeCode **retained_code,int64_t flags=0);
bool WinRegistryInit(CHashTable *table);
bool MakeCtrlsHelp();
bool MakeGodHelp();
