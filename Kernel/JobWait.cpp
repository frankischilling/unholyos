#include "KernelB.hpp"

// Based on Terry A. Davis's public-domain Kernel/Job.HC.
extern "C" uint64_t JobResScanCpp(CJob *rqst, int64_t *res);

extern "C" int64_t JobResGetCpp(CJob *rqst)
{
  auto *task = CurrentTask();
  auto *head = reinterpret_cast<CJob *>(&task->srv_ctrl.next_done);
  while (rqst ? !(__atomic_load_n(&rqst->flags, __ATOMIC_ACQUIRE) & JOBF_DONE)
              : __atomic_load_n(&head->next, __ATOMIC_RELAXED) == head) {
    __atomic_fetch_or(&task->task_flags, TASKF_IDLE, __ATOMIC_RELAXED);
    _YIELD();
  }
  __atomic_fetch_and(&task->task_flags, ~TASKF_IDLE, __ATOMIC_RELAXED);
  int64_t res;
  JobResScanCpp(rqst, &res);
  return res;
}

extern "C" void TaskWaitCpp(CTask *task, uint8_t cmd_line_pmt)
{
  if (!task)
    task = CurrentTask();
  auto old_flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  while (TaskValidateCpp(task)) {
    auto *filter = task->last_input_filter_task;
    if (filter == CurrentTask() || !TaskValidateCpp(filter) ||
        (filter->srv_ctrl.next_waiting ==
             reinterpret_cast<CJob *>(&filter->srv_ctrl.next_waiting) &&
         (filter->task_flags & TASKF_IDLE) &&
         (!cmd_line_pmt || (filter->task_flags & TASKF_CMD_LINE_PMT))))
      break;
    _YIELD();
  }
  SetRFlags(old_flags);
}
