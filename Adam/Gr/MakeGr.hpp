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
  CAdamSourceBinding transforms[5], geometry[18], depth_lines[2], points[4];
  bool prepared=false;
};

const char *MakeGr(CHashTable *table,CExeCode **retained_code,CGrStartup &startup);
const char *MakeGrStart(CHashTable *table,const CGrStartup &startup);
void MakeGrAbort(const CGrStartup &startup);
bool GrAOTHeaders(CHashTable *source,CHashTable *table);
