#pragma once

#include <stdint.h>

struct CHashTable;
struct CHashFun;
struct CExeCode;
struct CMeshEdVertex;
struct CMeshEdTri;

struct CGrDepthLineBinding
{
  CHashFun *fun=nullptr;
  uint8_t *original=nullptr;
  uintptr_t previous_source=0;
};

struct CGrStartup
{
  uintptr_t old_palette=0;
  CMeshEdVertex *vertices=nullptr;
  CMeshEdTri *triangles=nullptr;
  CGrDepthLineBinding depth_lines[2];
  bool prepared=false;
};

bool GrStageDepthLineSources(CHashTable *table,CGrStartup &startup);
void GrUnstageDepthLineSources(const CGrStartup &startup);
const char *MakeGr(CHashTable *table,CExeCode **retained_code,CGrStartup &startup);
const char *MakeGrStart(CHashTable *table,const CGrStartup &startup);
void MakeGrAbort(const CGrStartup &startup);
bool GrAOTHeaders(CHashTable *source,CHashTable *table);
