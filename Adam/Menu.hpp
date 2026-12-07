#pragma once

#include "../Kernel/KernelB.hpp"

constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;

CTask *MenuTask();
void MenuForgetTask(CTask *task);
bool MenuKeyStart();
extern "C" CMenu *MenuFileCpp(const char *filename,int64_t flags,CTask *task);
extern "C" bool MenuParseCpp(CCmpCtrl &cc,CTask *task,CMenuEntry **link,
                             const char *&error,uint64_t &exception);
int64_t MenuKeyMove(int64_t x,uint8_t key);
void DrawMenu(CDC *dc);
void MenuSend(CTask *focus);

extern CMenuEntry *sys_cur_submenu_entry;

inline void MenuSelect(CMenuEntry *entry)
{
  __atomic_store_n(&sys_cur_submenu_entry,entry,__ATOMIC_RELAXED);
}

inline CMenuEntry *MenuSelection()
{
  return __atomic_load_n(&sys_cur_submenu_entry,__ATOMIC_RELAXED);
}
