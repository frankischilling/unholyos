#include "MakeAdam.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

static_assert(offsetof(CTask, next_sibling_task) == 0xA0 &&
              offsetof(CTask, next_child_task) == 0xB0 &&
              offsetof(CTask, task_title) == 0x1C8);

extern "C" void TaskRepTaskCpp(CTask *task, uint64_t indent)
{
  const auto addr = reinterpret_cast<uintptr_t>(task);
  const uint64_t title[]{indent,
                         ' ',
                         addr,
                         addr,
                         uint64_t(task->task_num),
                         reinterpret_cast<uintptr_t>(task->task_title)};
  PrintCpp("%h*c$MA,T=\"%08X\",LM=\"Kill(0x%X);\n\",$ $BLACK$#%d$FG$ "
           "$TX,\"%$Q...\",SCX=16$\n",
           6, title);
  const uint64_t stats[]{indent + 2,
                         ' ',
                         TaskMemAllocedCpp(task, false),
                         task->task_flags,
                         task->display_flags,
                         task->win_inhibit};
  PrintCpp("%h*c%08X %04X:%04X:%08X\n", 6, stats);
  const auto end = reinterpret_cast<uintptr_t>(&task->next_child_task) -
                   offsetof(CTask, next_sibling_task);
  auto *task1 = task->next_child_task;
  while (reinterpret_cast<uintptr_t>(task1) != end) {
    TaskRepTaskCpp(task1, indent + 2);
    task1 = task1->next_sibling_task;
  }
}

extern "C" void TaskRepCpp()
{
  const auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  for (int64_t i = 0; i < mp_cnt; i++) {
    auto *c = &cpu_structs[i];
    const auto num = uint64_t(i);
    PrintCpp("$PURPLE$CPU%02X$FG$\n", 1, &num);
    TaskRepTaskCpp(c->seth_task, 2);
  }
  SetRFlags(flags);
}

extern "C" void TaskRepTaskGuestHC(), TaskRepGuestHC();

const CAdamAdapter adam_task_adapters[2]{{"TaskRepTask", 2, TaskRepTaskGuestHC},
                                         {"TaskRep", 0, TaskRepGuestHC}};
