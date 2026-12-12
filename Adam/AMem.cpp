#include "MakeAdam.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

static_assert(sizeof(CHeapCtrl) == 0x460 &&
              offsetof(CHeapCtrl, locked_flags) == 0x10 &&
              offsetof(CHeapCtrl, alloced_u8s) == 0x18 &&
              offsetof(CHeapCtrl, used_u8s) == 0x20 &&
              offsetof(CHeapCtrl, next_mem_blk) == 0x30 &&
              offsetof(CHeapCtrl, malloc_free_lst) == 0x48 &&
              offsetof(CHeapCtrl, heap_hash) == 0x60);
static_assert(offsetof(CTask, data_heap) == 0x28 &&
              offsetof(CMemUnused, size) == 8);

extern "C" uint64_t TaskMemAllocedCpp(CTask *task, uint8_t override_validate)
{
  if (!task)
    task = CurrentTask();
  if (override_validate || TaskValidateCpp(task)) {
    uint64_t res = task->code_heap->alloced_u8s;
    if (task->code_heap != task->data_heap)
      res += task->data_heap->alloced_u8s;
    return res;
  }
  return 0;
}

extern "C" uint64_t TaskMemUsedCpp(CTask *task, uint8_t override_validate)
{
  if (!task)
    task = CurrentTask();
  if (override_validate || TaskValidateCpp(task)) {
    uint64_t res = task->code_heap->used_u8s;
    if (task->data_heap != task->code_heap)
      res += task->data_heap->used_u8s;
    return res;
  }
  return 0;
}

static void HeapRepLocked(CHeapCtrl *code, CHeapCtrl *data)
{
  for (size_t i = 0; i < MEM_HEAP_HASH_SIZE >> 3; i++) {
    uint64_t cnt = 0;
    for (auto *uum = code->heap_hash[i]; uum; uum = uum->next)
      cnt += uum->size;
    if (data != code)
      for (auto *uum = data->heap_hash[i]; uum; uum = uum->next)
        cnt += uum->size;
    if (cnt) {
      const uint64_t args[]{i << 3, cnt};
      PrintCpp("%03X:%08X\n", 2, args);
    }
  }
  PutKeyCpp('\n', 0);

  auto free_list = [](const CHeapCtrl *hc) {
    for (auto *uum = hc->malloc_free_lst; uum; uum = uum->next) {
      const uint64_t size = uum->size;
      PrintCpp("%X, ", 1, &size);
    }
  };
  free_list(code);
  if (data != code)
    free_list(data);
}

extern "C" bool HeapRepCpp(CTask *task)
{
  if (!task || task == CurrentTask()) {
    PutS("Task can't HeapRep on self.\n");
    return false;
  }
  if (!TaskValidateCpp(task))
    return false;
  auto *code = task->code_heap, *data = task->data_heap;
  CMemLock code_lock(code->locked_flags);
  if (data != code) {
    CMemLock data_lock(data->locked_flags);
    HeapRepLocked(code, data);
  } else
    HeapRepLocked(code, code);
  return true;
}

static bool HeapContains(const uint8_t *a, const CHeapCtrl *hc)
{
  const auto addr = reinterpret_cast<uintptr_t>(a);
  for (auto *m = hc->next_mem_blk;
       m != reinterpret_cast<const CMemBlk *>(&hc->next_mem_blk); m = m->next) {
    const auto start = reinterpret_cast<uintptr_t>(m);
    if (addr >= start && addr < start + (uint64_t(m->pags) << MEM_PAG_BITS))
      return true;
  }
  return false;
}

extern "C" bool IsInHeapCtrlCpp(const uint8_t *a, CHeapCtrl *hc, uint8_t lock)
{
  if (lock) {
    CMemLock guard(hc->locked_flags);
    return HeapContains(a, hc);
  }
  const auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  const auto res = HeapContains(a, hc);
  SetRFlags(flags);
  return res;
}

extern "C" bool HeapCtrlWalkCpp(CHeapCtrl *hc)
{
  CMemLock guard(hc->locked_flags);
  // The caller already owns the heap lock with interrupts disabled.
  auto walk = [hc](CMemUnused *uum) {
    while (uum) {
      if (!HeapContains(reinterpret_cast<uint8_t *>(uum), hc))
        return false;
      uum = uum->next;
    }
    return true;
  };
  for (auto *uum : hc->heap_hash)
    if (!walk(uum))
      return false;
  return walk(hc->malloc_free_lst);
}

extern "C" bool IsInHeapCpp(const uint8_t *a, CTask *task, uint8_t lock)
{
  if (!task)
    task = CurrentTask();
  return TaskValidateCpp(task) && (IsInHeapCtrlCpp(a, task->code_heap, lock) ||
                                   (task->data_heap != task->code_heap &&
                                    IsInHeapCtrlCpp(a, task->data_heap, lock)));
}

extern "C" bool HeapWalkCpp(CTask *task)
{
  if (!task)
    task = CurrentTask();
  return TaskValidateCpp(task) && HeapCtrlWalkCpp(task->code_heap) &&
         (task->data_heap == task->code_heap ||
          HeapCtrlWalkCpp(task->data_heap));
}

extern "C" {
void TaskMemAllocedGuestHC(), TaskMemUsedGuestHC(), HeapRepGuestHC();
void IsInHeapCtrlGuestHC(), HeapCtrlWalkGuestHC(), IsInHeapGuestHC(),
    HeapWalkGuestHC();
}

const CAdamAdapter adam_mem_adapters[7]{
    {"TaskMemAlloced", 2, TaskMemAllocedGuestHC},
    {"TaskMemUsed", 2, TaskMemUsedGuestHC},
    {"HeapRep", 1, HeapRepGuestHC},
    {"IsInHeapCtrl", 3, IsInHeapCtrlGuestHC},
    {"HeapCtrlWalk", 1, HeapCtrlWalkGuestHC},
    {"IsInHeap", 3, IsInHeapGuestHC},
    {"HeapWalk", 1, HeapWalkGuestHC}};
