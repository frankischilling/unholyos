#include "KernelB.hpp"

static void TaskFocusNext()
{
  auto *start = sys_focus_task;
  sys_focus_task = nullptr;
  if (!TaskValidateCpp(start))
    start = adam_task;
  auto *task = start->next_task;
  do {
    if (!(task->win_inhibit & WIF_SELF_FOCUS)) {
      sys_focus_task = task;
      if (auto target=ext[EXT_WIN_TO_TOP])
        CallHolyC2(reinterpret_cast<uintptr_t>(target),reinterpret_cast<uintptr_t>(task),true);
      return;
    }
    task = task->next_task;
  } while (task != start);
}

static CTask *EndFocusUser(CTask *next)
{
  auto *task = sys_focus_task;
  TaskFocusNext();
  if (TaskValidateCpp(task) && !(task->win_inhibit & WIF_SELF_FOCUS) &&
      KillTask(task, false))
    return task;
  return next;
}

extern "C" CTask *HandleSysFKeyEvent(CTask *next)
{
  constexpr uint64_t tab = 1ULL << CTRL_ALT_TAB, kill = 1ULL << CTRL_ALT_X,
                     stop = 1ULL << CTRL_ALT_C;
  while (__atomic_fetch_and(&sys_ctrl_alt_flags, ~tab, __ATOMIC_RELAXED) & tab)
    TaskFocusNext();
  if (__atomic_fetch_and(&sys_ctrl_alt_flags, ~kill, __ATOMIC_RELAXED) & kill)
    return EndFocusUser(next);
  if (__atomic_fetch_and(&sys_ctrl_alt_flags, ~stop, __ATOMIC_RELAXED) & stop)
    return BreakFocusUser(next);
  return next;
}

extern "C" void TaskQueInsCpp(CTask *task, CTask *pred)
{
  uint64_t rflags;
  asm volatile("pushfq; popq %0; cli" : "=r"(rflags) : : "memory");
  if (!pred)
    pred = CurrentTask();
  auto *last = pred->last_task;
  last->next_task = pred->last_task = task;
  task->last_task = last;
  task->next_task = pred;
  if (task->display_flags & DISPLAYF_SHOW)
    __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1, __ATOMIC_RELAXED);
  asm volatile("pushq %0; popfq" : : "r"(rflags) : "cc", "memory");
}

extern "C" void TaskQueRemCpp(CTask *task)
{
  uint64_t rflags;
  asm volatile("pushfq; popq %0; cli" : "=r"(rflags) : : "memory");
  auto *next = task->next_task;
  auto *last = task->last_task;
  last->next_task = next;
  next->last_task = last;
  if (task->display_flags & DISPLAYF_SHOW)
    __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1, __ATOMIC_RELAXED);
  asm volatile("pushq %0; popfq" : : "r"(rflags) : "cc", "memory");
}

bool TaskQueInsChild(CTask *task)
{
  CMemLock lock(task_tree_flags);
  auto *parent = task->parent_task;
  if (!TaskValidateCpp(parent))
    return false;
  task->gs = parent->gs;
  task->hash_table->next = parent->hash_table;
  auto *pred = parent->last_child_task;
  auto *last = pred->last_sibling_task;
  last->next_sibling_task = pred->last_sibling_task = task;
  task->last_sibling_task = last;
  task->next_sibling_task = pred;
  return true;
}
