#pragma once

struct CHashTable;

bool HomeSysInit();
bool StartUpTasks();
void HomeLocalize();
extern "C" bool MakeHome(CHashTable *kernel);
