#pragma once

#include "../Kernel/KernelB.hpp"

struct CExeCode;
struct CHashTable;

struct CAdamSourceBinding
{
  CHashFun *fun = nullptr;
  uint8_t *original = nullptr;
  uintptr_t *source = nullptr;
  uintptr_t previous_source = 0;
};

struct CAdamAdapter
{
  const char *name;
  uint32_t arg_cnt;
  void (*entry)();
  uintptr_t *source = nullptr;
  bool variadic = false;
};

// Bind before later files emit direct calls. Keep the compiled HolyC bodies
// for the source maps and for calls that need the original graphics path.
template <size_t Count>
static bool AdamStageSources(CHashTable *table,
                             CAdamSourceBinding (&bindings)[Count],
                             const CAdamAdapter (&adapters)[Count])
{
  CHashFun *functions[Count];
  for (size_t i = 0; i < Count; i++) {
    const auto &a = adapters[i];
    auto *fun = reinterpret_cast<CHashFun *>(
        HashSingleTableFind(a.name, table, HTT_FUN));
    // The caller removes the fixed arguments, argc and argv for GrPrint.
    if (!fun || !fun->exe_addr || !fun->cls.sym.dbg_info ||
        fun->arg_cnt != a.arg_cnt ||
        bool(fun->cls.flags & FF_DOT_DOT_DOT) != a.variadic ||
        (a.variadic ? FunPopsArgs(*fun) : fun->arg_cnt && !FunPopsArgs(*fun)) ||
        fun->exe_addr == reinterpret_cast<uint8_t *>(a.entry))
      return false;
    functions[i] = fun;
  }
  for (size_t i = 0; i < Count; i++) {
    auto *fun = functions[i];
    const auto &a = adapters[i];
    bindings[i] = {fun, fun->exe_addr, a.source,
                   a.source ? __atomic_load_n(a.source, __ATOMIC_ACQUIRE) : 0};
    if (a.source)
      __atomic_store_n(a.source, reinterpret_cast<uintptr_t>(fun->exe_addr),
                       __ATOMIC_RELEASE);
    fun->exe_addr = reinterpret_cast<uint8_t *>(a.entry);
  }
  return true;
}

uintptr_t CmpSysExport(const char *name);

struct CAdamKernelSource
{
  const char *name;
  uint32_t arg_cnt;
  bool variadic = false;
};

template <size_t Count>
static bool AdamStageKernelSources(CHashTable *table,
                                   CAdamSourceBinding (&bindings)[Count],
                                   const CAdamKernelSource (&sources)[Count])
{
  CAdamAdapter adapters[Count];
  for (size_t i = 0; i < Count; i++) {
    const auto &source = sources[i];
    auto entry = reinterpret_cast<void (*)()>(CmpSysExport(source.name));
    if (!entry)
      return false;
    adapters[i] = {source.name, source.arg_cnt, entry, nullptr,
                   source.variadic};
  }
  return AdamStageSources(table, bindings, adapters);
}

template <size_t Count>
static void AdamUnstageSources(const CAdamSourceBinding (&bindings)[Count])
{
  for (const auto &binding : bindings)
    if (binding.fun) {
      binding.fun->exe_addr = binding.original;
      if (binding.source)
        __atomic_store_n(binding.source, binding.previous_source,
                         __ATOMIC_RELEASE);
    }
}

extern const CAdamAdapter adam_math_adapters[16], adam_ode_adapters[28];
extern const CAdamAdapter adam_mem_adapters[7], adam_task_adapters[2];
extern "C" uint64_t TaskMemAllocedCpp(CTask *task, uint8_t override_validate);
extern "C" uint64_t TaskMemUsedCpp(CTask *task, uint8_t override_validate);
bool HeapLogBind(CHashTable *table);
bool MemRepBind(CHashTable *table);
bool AdamSourceLoad(const char *file, CExeCode **retained_code,
                    int64_t flags = 0);
bool WinRegistryInit(CHashTable *table);
bool MakeCtrlsHelp();
bool MakeGodHelp();
