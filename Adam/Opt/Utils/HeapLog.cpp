#include "../../MakeAdam.hpp"
#include "../../../Compiler/CompilerA.hpp"
#include "../../../Compiler/RuntimeHeaders.hpp"

// Adam/Opt/Utils/HeapLog.HC by Terry A. Davis.
constexpr int64_t HL_CALLER_DEPTH = 5, HL_HASH_SIZE = 0x1000;

struct CHeapLog
{
  CHeapLog *next, *last;
  union {
    uint8_t *addr;
    int64_t size;
  };
  int64_t cnt;
  uint8_t *caller[HL_CALLER_DEPTH];
};

struct CHeapLogHash
{
  CHeapLog *next, *last;
};

static_assert(sizeof(CHeapLog) == 72 && offsetof(CHeapLog, addr) == 16 &&
              offsetof(CHeapLog, cnt) == 24 && offsetof(CHeapLog, caller) == 32);
static_assert(sizeof(CHeapLogHash) == 16 && offsetof(CHeapLogHash, last) == 8);

// Keep the three variables in the original Adam symbol table.
static CHeapCtrl **heaplog_hc_watched, **heaplog_hc;
static CHeapLogHash **heaplog_head;

extern "C" {
CHeapCtrl *HeapCtrlInitCpp(CHeapCtrl *, CTask *, CBlkPool *);
CHeapCtrl *MHeapCtrlCpp(const void *);
uint8_t *CallerCpp(const uintptr_t *, int64_t);
void PrintCpp(const char *, int64_t, const uint64_t *);
void HeapLogMAllocGuestHC();
void HeapLogFreeGuestHC();
void HeapLogGuestHC();
void HeapLogAddrRepGuestHC();
void HeapLogSizeRepGuestHC();
}

template <class... T> static void HeapLogPrint(const char *fmt, T... args)
{
  uint64_t values[]{uint64_t(args)..., 0};
  PrintCpp(fmt, sizeof...(args), values);
}

static CHeapLogHash *HeapLogHashNew()
{
  auto *head = reinterpret_cast<CHeapLogHash *>(
      MAlloc(sizeof(CHeapLogHash) * HL_HASH_SIZE, *heaplog_hc));
  if (head)
    for (int64_t i = 0; i < HL_HASH_SIZE; i++)
      QueInit(head[i].next, head[i].last);
  return head;
}

static bool HeapLogActive()
{
  return __atomic_load_n(&SYS_SEMAS[SEMA_HEAPLOG_ACTIVE].flags,
                         __ATOMIC_ACQUIRE) & 1;
}

static bool HeapLogWatched(uint8_t *addr)
{
  return addr && MHeapCtrlCpp(addr) ==
                     __atomic_load_n(heaplog_hc_watched, __ATOMIC_ACQUIRE);
}

extern "C" void HeapLogMAllocCpp(uint8_t *addr, const uintptr_t *frame)
{
  // Reject allocations on the logger's own heap before taking the lock.
  if (!HeapLogWatched(addr))
    return;
  CMemLock lock(SYS_SEMAS[SEMA_HEAPLOG_LOCK].flags);
  if (!HeapLogActive() || !HeapLogWatched(addr))
    return;
  auto *hl = reinterpret_cast<CHeapLog *>(MAlloc(sizeof(CHeapLog), *heaplog_hc));
  if (!hl)
    return;
  hl->addr = addr;
  // The adapter supplies the callback's frame. Caller(i+2) includes
  // Caller's own HolyC frame one level below it.
  for (int64_t i = 0; i < HL_CALLER_DEPTH; i++)
    hl->caller[i] = CallerCpp(frame, i + 1);
  auto &bucket = (*heaplog_head)[(uintptr_t(addr) >> 3) & (HL_HASH_SIZE - 1)];
  QueIns(*hl, *bucket.last);
}

extern "C" void HeapLogFreeCpp(uint8_t *addr)
{
  if (!HeapLogWatched(addr))
    return;
  CMemLock lock(SYS_SEMAS[SEMA_HEAPLOG_LOCK].flags);
  if (!HeapLogActive() || !HeapLogWatched(addr))
    return;
  auto &bucket = (*heaplog_head)[(uintptr_t(addr) >> 3) & (HL_HASH_SIZE - 1)];
  for (auto *hl = bucket.next; hl != reinterpret_cast<CHeapLog *>(&bucket);
       hl = hl->next)
    if (hl->addr == addr) {
      QueRem(*hl);
      Free(hl);
      return;
    }
}

static bool HeapLogPause()
{
  if (__atomic_fetch_and(&SYS_SEMAS[SEMA_HEAPLOG_ACTIVE].flags, ~uint64_t{1},
                         __ATOMIC_ACQ_REL) & 1)
    return true;
  HeapLogPrint("HeapLog Not Active\n");
  return false;
}

static void HeapLogResume()
{
  __atomic_fetch_or(&SYS_SEMAS[SEMA_HEAPLOG_ACTIVE].flags, 1, __ATOMIC_RELEASE);
}

extern "C" bool HeapLogCpp(uint8_t val, CTask *task)
{
  if (val) {
    if (HeapLogActive()) {
      HeapLogPrint("HeapLog Already Active\n");
      return true;
    }
    if (!task)
      task = CurrentTask();
    auto *watched = TaskValidateCpp(task) ? task->data_heap
                                         : reinterpret_cast<CHeapCtrl *>(task);
    CMemLock lock(SYS_SEMAS[SEMA_HEAPLOG_LOCK].flags);
    if (*heaplog_hc)
      return true;
    *heaplog_hc = HeapCtrlInitCpp(nullptr, nullptr, SYS_DATA_BP);
    if (!*heaplog_hc)
      return false;
    *heaplog_head = HeapLogHashNew();
    if (!*heaplog_head) {
      HeapCtrlDel(*heaplog_hc);
      *heaplog_hc = nullptr;
      return false;
    }
    __atomic_store_n(heaplog_hc_watched, watched, __ATOMIC_RELEASE);
    __atomic_store_n(&ext[EXT_HEAPLOG_MALLOC],
                     reinterpret_cast<CExt>(HeapLogMAllocGuestHC), __ATOMIC_RELEASE);
    __atomic_store_n(&ext[EXT_HEAPLOG_FREE],
                     reinterpret_cast<CExt>(HeapLogFreeGuestHC), __ATOMIC_RELEASE);
    HeapLogResume();
    return false;
  }
  if (!HeapLogPause())
    return false;
  CMemLock lock(SYS_SEMAS[SEMA_HEAPLOG_LOCK].flags);
  HeapCtrlDel(*heaplog_hc);
  *heaplog_head = nullptr;
  *heaplog_hc = nullptr;
  __atomic_store_n(&ext[EXT_HEAPLOG_MALLOC], nullptr, __ATOMIC_RELEASE);
  __atomic_store_n(&ext[EXT_HEAPLOG_FREE], nullptr, __ATOMIC_RELEASE);
  return true;
}

static void HeapLogCallers(const CHeapLog &hl)
{
  for (auto *addr : hl.caller)
    HeapLogPrint(" %P", addr);
  HeapLogPrint("\n");
}

static void HeapLogTotal(int64_t total, bool leave_it)
{
  HeapLogPrint("\n$LTRED$Total:%08X$FG$\n", total);
  HeapLogResume();
  if (!leave_it)
    HeapLogCpp(false, nullptr);
}

// Disabling the hook stops new callbacks. Wait for any in-flight change
// before walking the queues with interrupts enabled.
static bool HeapLogSnapshot()
{
  if (!HeapLogPause())
    return false;
  CMemLock lock(SYS_SEMAS[SEMA_HEAPLOG_LOCK].flags);
  return true;
}

extern "C" void HeapLogAddrRepCpp(uint8_t leave_it)
{
  if (!HeapLogSnapshot())
    return;
  HeapLogPrint("$WW,0$");
  int64_t total = 0;
  for (int64_t i = 0; i < HL_HASH_SIZE; i++) {
    auto &bucket = (*heaplog_head)[i];
    auto *p = bucket.next;
    while (p != reinterpret_cast<CHeapLog *>(&bucket)) {
      const auto hl = *p;
      auto size = MSize(hl.addr);
      HeapLogPrint("$PURPLE$%08X$FG$ %08X", size, hl.addr);
      HeapLogCallers(hl);
      total += size;
      p = hl.next;
    }
  }
  HeapLogTotal(total, leave_it);
}

extern "C" void HeapLogSizeRepCpp(uint8_t leave_it)
{
  if (!HeapLogSnapshot())
    return;
  auto *size_head = HeapLogHashNew();
  if (!size_head) {
    HeapLogResume();
    return;
  }
  HeapLogPrint("$WW,0$");
  for (int64_t i = 0; i < HL_HASH_SIZE; i++) {
    auto &bucket = (*heaplog_head)[i];
    for (auto *p = bucket.next; p != reinterpret_cast<CHeapLog *>(&bucket);
         p = p->next) {
      const auto hl = *p;
      const int64_t size = MSize(hl.addr);
      auto &sizes = size_head[((size >> 3) + uintptr_t(hl.caller[0])) &
                              (HL_HASH_SIZE - 1)];
      auto *s = sizes.next;
      for (; s != reinterpret_cast<CHeapLog *>(&sizes); s = s->next) {
        if (s->size != size)
          continue;
        int64_t j = 0;
        while (j < HL_CALLER_DEPTH && hl.caller[j] == s->caller[j])
          j++;
        if (j == HL_CALLER_DEPTH)
          break;
      }
      if (s != reinterpret_cast<CHeapLog *>(&sizes)) {
        s->cnt++;
        continue;
      }
      s = reinterpret_cast<CHeapLog *>(MAlloc(sizeof(CHeapLog), *heaplog_hc));
      if (!s)
        continue;
      *s = hl;
      s->size = size;
      s->cnt = 1;
      QueIns(*s, *sizes.last);
    }
  }
  int64_t total = 0;
  for (int64_t i = 0; i < HL_HASH_SIZE; i++) {
    auto *p = size_head[i].next;
    while (p != reinterpret_cast<CHeapLog *>(&size_head[i])) {
      auto *next = p->next;
      const auto bytes = p->size * p->cnt;
      HeapLogPrint("%08X*%08X=%08X", p->size, p->cnt, bytes);
      HeapLogCallers(*p);
      total += bytes;
      Free(p);
      p = next;
    }
  }
  Free(size_head);
  HeapLogTotal(total, leave_it);
}

bool HeapLogBind(CHashTable *table)
{
  auto *record = FindType("CHeapLog", table);
  auto *bucket = FindType("CHeapLogHash", table);
  auto *heap = FindType("CHeapCtrl", table);
  auto field = [](CHashClass *cls, const char *name, int64_t offset) {
    auto *member = MemberFind(name, cls);
    return member && member->offset == offset;
  };
  if (!record || !bucket || !heap || record->size != sizeof(CHeapLog) ||
      bucket->size != sizeof(CHeapLogHash) ||
      !field(record, "next", offsetof(CHeapLog, next)) ||
      !field(record, "last", offsetof(CHeapLog, last)) ||
      !field(record, "addr", offsetof(CHeapLog, addr)) ||
      !field(record, "size", offsetof(CHeapLog, size)) ||
      !field(record, "cnt", offsetof(CHeapLog, cnt)) ||
      !field(record, "caller", offsetof(CHeapLog, caller)) ||
      !field(bucket, "next", offsetof(CHeapLogHash, next)) ||
      !field(bucket, "last", offsetof(CHeapLogHash, last)))
    return false;
  auto variable = [&](const char *name, CHashClass *type) -> uint8_t * {
    auto *var = reinterpret_cast<CHashGlblVar *>(
        HashSingleTableFind(name, table, HTT_GLBL_VAR));
    return var && var->var_class == type + 1 && var->size == sizeof(void *) &&
                   !var->flags && !var->dim.next
               ? var->data_addr
               : nullptr;
  };
  auto *watched = variable("heaplog_hc_watched", heap);
  auto *hc = variable("heaplog_hc", heap);
  auto *head = variable("heaplog_head", bucket);
  if (!watched || !hc || !head)
    return false;
  static constexpr CAdamAdapter adapters[]{
      {"HeapLogMAlloc", 1, HeapLogMAllocGuestHC},
      {"HeapLogFree", 1, HeapLogFreeGuestHC},
      {"HeapLog", 2, HeapLogGuestHC},
      {"HeapLogAddrRep", 1, HeapLogAddrRepGuestHC},
      {"HeapLogSizeRep", 1, HeapLogSizeRepGuestHC}};
  CAdamSourceBinding bindings[sizeof(adapters) / sizeof(adapters[0])];
  if (!AdamStageSources(table, bindings, adapters))
    return false;
  heaplog_hc_watched = reinterpret_cast<CHeapCtrl **>(watched);
  heaplog_hc = reinterpret_cast<CHeapCtrl **>(hc);
  heaplog_head = reinterpret_cast<CHeapLogHash **>(head);
  return true;
}
