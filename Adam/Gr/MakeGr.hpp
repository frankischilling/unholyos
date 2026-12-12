#pragma once

#include "../MakeAdam.hpp"

struct CHashTable;
struct CHashFun;
struct CExeCode;
struct CMeshEdVertex;
struct CMeshEdTri;

struct CGrStartup
{
  uintptr_t old_palette=0;
  CMeshEdVertex *vertices=nullptr;
  CMeshEdTri *triangles=nullptr;
  CAdamSourceBinding contexts[26], geometry[27], depth_lines[2], points[5];
  CAdamSourceBinding fills[3], composites[5];
  bool prepared=false;
};

const char *MakeGr(CHashTable *table,CExeCode **retained_code,CGrStartup &startup);
const char *MakeGrStart(CHashTable *table,const CGrStartup &startup);
void MakeGrAbort(const CGrStartup &startup);
bool GrAOTHeaders(CHashTable *source,CHashTable *table);
