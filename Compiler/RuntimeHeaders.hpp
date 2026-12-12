#pragma once

#include "../Kernel/KernelB.hpp"

bool CmpDefine(CHashTable *table, const char *name, const char *value);
CHashClass *FindType(const char *name, CHashTable *table);
bool CmpKernelGlobal(CHashTable *table, const char *name, CHashClass *cls,
                     void *addr, size_t count = 0, CHashFun *fun_ptr = nullptr,
                     const char *import_name = nullptr, bool is_public = true);
CHashClass *CmpKernelClass(CHashTable *table, const char *name, size_t size,
                          bool is_public=true);
bool CmpKernelCallback(CHashTable *table, CHashClass &record,
                       const char *member, size_t offset,
                       CHashClass &result, unsigned argc,
                       const char *const *names,
                       CHashClass *const *types,bool variadic=false,unsigned stars=1);
bool CmpMemberFormat(CMemberLst &member, const char *format, CHeapCtrl *heap);
bool CmpKernelRecords(CHashTable *table, CHashClass *task);
bool CmpAdamRecords(CHashTable *table, CHashClass *task);
bool CmpAdamSourceLinks(CHashTable *table);
bool CmpRuntimeHeaders(CHashTable *table);
bool CmpLexData(CHashTable *table, CHashClass *task);
