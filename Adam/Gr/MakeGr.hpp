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
  CAdamSourceBinding text_base[3], palette[6];
  CAdamSourceBinding contexts[26], geometry[27], bitmap_adapters[4], bitmap[13];
  CAdamSourceBinding points[7], primitives[29], composites[8], cursors[2],
      captures[2], sprite_records[7], sprite_plot[11], sprite_write[2],
      sprite_read[2], mesh[44], bitmap_editor[7], sidebar[4], edit_queue[23],
      main_editor[21];
  const char *bitmap_menu = nullptr;
  const char *edit_menu = nullptr;
  const int64_t **sprite_sizes = nullptr, *old_sprite_sizes = nullptr;
  bool prepared=false;
};

const char *MakeGr(CHashTable *table,CExeCode **retained_code,CGrStartup &startup);
const char *MakeGrStart(CHashTable *table,const CGrStartup &startup);
void MakeGrAbort(const CGrStartup &startup);
bool GrAOTHeaders(CHashTable *source,CHashTable *table);
