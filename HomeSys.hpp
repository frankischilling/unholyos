#pragma once

struct CHashTable;

struct CHomeExport
{
  const char *name;
  void (*entry)();
};

bool HomeExports(const CHomeExport *exports,unsigned count,const char *decls);
bool HomeInclude(const char *name, bool *found);
bool MakeBoot();
bool MakeUtils();
bool HomeWrappers();
bool HomeKeyPlugIns();
bool HomeSysInit();
bool StartUpTasks();
void HomeLocalize();
extern "C" bool MakeHome(CHashTable *kernel);
