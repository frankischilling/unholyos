#include "../Kernel/KernelB.hpp"
#include "../Compiler/CompilerA.hpp"
#include "../Compiler/CompilerB.hpp"
#include "../Compiler/RuntimeHeaders.hpp"
#include "MakeAdam.hpp"
#include "AMathODE.hpp"
#include "DolDoc/DolDoc.hpp"
#include "Gr/MakeGr.hpp"

CExeCode *adam_source_code;
static CHashTable *adam_source_table;

// These tables are private until all startup declarations succeed. Release
// generated functions before their metadata; borrowed native entry points
// and internal opcodes are not allocations of the source namespace.
static void AdamSourceDel(CHashTable *table, CHashTable *kernel)
{
  while (table != kernel) {
    auto *next = table->next;
    for (int64_t i = 0; i <= table->mask; ++i)
      for (auto *entry = table->body[i]; entry; entry = entry->next)
        if (entry->type & HTT_FUN) {
          auto *fun = reinterpret_cast<CHashFun *>(entry);
          if (!(fun->cls.flags & (CF_EXTERN | FF__EXTERN | FF_INTERNAL)))
            Free(fun->exe_addr);
          for (auto *member = fun->cls.member_lst_and_root; member;
               member = member->next)
            if (member->flags & MLF_STATIC)
              Free(member->static_data);
        } else if (entry->type & HTT_DEFINE_STR)
          Free(reinterpret_cast<CHashDefineStr *>(entry)->sub_idx);
    HashTableDelCpp(table);
    table = next;
  }
}

static bool AdamMemAOTHeaders(CHashTable *table)
{
  auto *heap=CurrentTask()->data_heap;
  CHashClass *types[]{FindType("CTask",table)+1,FindType("Bool",table)};
  const char *names[]{"TaskMemAlloced","TaskMemUsed"};
  for (const auto *name : names) {
    auto *source=reinterpret_cast<const CHashFun *>(
        HashSingleTableFind(name,adam_source_table,HTT_FUN));
    if (!source || !source->exe_addr || source->arg_cnt!=2 || !FunPopsArgs(*source))
      return false;
    auto *fun=PrsFunNew();
    if (!fun)
      return false;
    auto &hash=fun->cls.sym.hash;
    hash.type=HTT_FUN|HTF_PUBLIC;
    hash.str=StrNew(name,heap);
    const auto *arg=source->cls.member_lst_and_root;
    for (auto *type : types) {
      auto *str=arg && hash.str ? StrNew(arg->str,heap) : nullptr;
      auto *member=str ? MemberAdd(fun->cls,str,*type,16+8*fun->arg_cnt) : nullptr;
      if (!member) {
        Free(str);
        HashDel(&hash);
        return false;
      }
      member->flags|=arg->flags&MLF_DFT_AVAILABLE;
      member->dft_val=arg->dft_val;
      arg=arg->next;
      fun->arg_cnt++;
    }
    fun->cls.flags=FF__EXTERN|FF_RET1;
    fun->return_class=FindType("I64",table);
    fun->exe_addr=source->exe_addr;
    HashAdd(&hash,table);
  }
  return true;
}

bool AdamAOTHeaders(CHashTable *table)
{
  return !adam_source_table || (GrAOTHeaders(adam_source_table,table) &&
                                AdamMemAOTHeaders(table));
}

bool AdamSourceLoad(const char *file,CExeCode **retained_code,int64_t flags)
{
  SerialPutS("UnholyOS: loading Adam source ");
  SerialPutS(file);
  SerialPutS("\r\n");
  // A missing include is normally treated as empty by the HolyC lexer.
  auto *source=FileReadCpp(file,nullptr,nullptr);
  if (!source)
    return false;
  Free(source);
  const uint64_t name=reinterpret_cast<uintptr_t>(file);
  auto *program=MStrPrintCpp(
      "#exe {Option(OPTf_WARN_PAREN,ON);Option(OPTf_WARN_DUP_TYPES,ON);}\n"
      "#include \"%s\";",1,&name);
  if (!program)
    return false;
  const auto result=ExePutSRetained(program,file,flags,nullptr,retained_code);
  Free(program);
  return result.okay && !result.exception;
}

bool MakeAdam()
{
  auto *task = CurrentTask();
  auto *old_fun = task->last_fun;
  auto *kernel = task->hash_table;
  auto *code_heap = task->code_heap;
  auto *data_heap = task->data_heap;
  const auto code_used = code_heap->used_u8s;
  const auto data_used = data_heap->used_u8s;
  auto *table = HashTableNew(1024, data_heap);
  if (!table)
    return false;
  table->next = kernel;
  task->hash_table = table;
  CExeCode *retained_code = nullptr;
  CAdamSourceBinding math[16], training[9], mem[7], tasks[2], ode[28];
  CGrStartup graphics;

  auto fail = [&](const char *file) {
    MakeGrAbort(graphics);
    AdamUnstageSources(ode);
    AdamUnstageSources(tasks);
    AdamUnstageSources(mem);
    AdamUnstageSources(training);
    AdamUnstageSources(math);
    // No child may inherit partially initialized compiler symbols.
    task->hash_table = kernel;
    task->last_fun = old_fun;
    AdamSourceDel(table, kernel);
    while (retained_code) {
      auto *record = retained_code;
      retained_code = record->next;
      Free(record->machine);
      Free(record);
    }
    SerialPutS("UnholyOS: Adam source failed ");
    SerialPutS(file);
    SerialPutS("\r\n");
    SerialPutS("UnholyOS: Adam source rollback, code bytes ");
    SerialPutHex(code_heap->used_u8s - code_used);
    SerialPutS(", data bytes ");
    SerialPutHex(data_heap == code_heap ? 0 : data_heap->used_u8s - data_used);
    SerialPutS("\r\n");
    return false;
  };

  constexpr const char *exts_source = "/Adam/AExts.HC";
  constexpr const char *math_source = "/Adam/AMath.HC";
  if (!AdamSourceLoad(exts_source, &retained_code))
    return fail(exts_source);
  if (!AdamSourceLoad(math_source, &retained_code) ||
      !AdamStageSources(table, math, adam_math_adapters))
    return fail(math_source);
  constexpr const char *training_source = "/Adam/Training.HC";
  static constexpr CAdamKernelSource training_functions[]{
      {"KeyMapKeyMStrPrint", 4},
      {"KeyMapKeyPrint", 4},
      {"KeyMapCtrlAltFamily", 2},
      {"KMComparePrepare", 2},
      {"KMCompare", 2},
      {"KeyMapFamily2", 3},
      {"KeyMapFamily", 4},
      {"KeyMap", 1},
      {"TipOfDay", 1}};
  if (!AdamSourceLoad(training_source, &retained_code) ||
      !AdamStageKernelSources(table, training, training_functions))
    return fail(training_source);
  constexpr const char *mem_source = "/Adam/AMem.HC";
  if (!AdamSourceLoad(mem_source, &retained_code) ||
      !AdamStageSources(table, mem, adam_mem_adapters))
    return fail(mem_source);
  constexpr const char *task_source = "/Adam/TaskRep.HC";
  if (!AdamSourceLoad(task_source, &retained_code) ||
      !AdamStageSources(table, tasks, adam_task_adapters))
    return fail(task_source);
  constexpr const char *ode_source = "/Adam/AMathODE.HC";
  static constexpr CAdamKernelSource ode_functions[]{
      {"LowPass1", 4},
      {"ODERstPtrs", 1},
      {"ODENew", 3},
      {"ODEPause", 2},
      {"ODEDel", 1},
      {"ODESize", 1},
      {"ODESetMassesPtrs", 3},
      {"ODEState2Internal", 1},
      {"ODEInternal2State", 1},
      {"ODERenum", 1},
      {"MassFind", 4},
      {"SpringFind", 4},
      {"MassOrSpringFind", 6},
      {"MassFindNum", 2},
      {"ODERstInactive", 1},
      {"ODECalcSprings", 1},
      {"ODECalcDrag", 1},
      {"ODEApplyAccelerationLimit", 1},
      {"ODEMPTask", 1},
      {"ODEMPWake", 1},
      {"ODEMPSleep", 1},
      {"ODECallMPDerivative", 4},
      {"ODECallDerivative", 4},
      {"ODEOneStep", 1},
      {"ODERK4OneStep", 1},
      {"ODECashKarp", 1},
      {"ODERK5OneStep", 1},
      {"ODEsUpdate", 1}};
  if (!AdamSourceLoad(ode_source, &retained_code) ||
      !AdamStageKernelSources(table, ode, ode_functions))
    return fail(ode_source);

  auto *factor = reinterpret_cast<CHashGlblVar *>(
      HashSingleTableFind("ode_alloced_factor", table, HTT_GLBL_VAR));
  if (!factor || !factor->var_class || !factor->data_addr ||
      factor->size != int64_t(sizeof(COdeF64)) ||
      ClassRawType(*factor->var_class) != RT_F64)
    return fail(ode_source);
  if (const auto *file=MakeGr(table,&retained_code,graphics))
    return fail(file);
  if (!WinRegistryInit(table))
    return fail("/Adam/WinRegistry.cpp");
  if (!DolDocHelpInit())
    return fail("/Adam/DolDoc/MakeDocHelp.cpp");
  if (!MakeCtrlsHelp())
    return fail("/Adam/Ctrls/MakeCtrls.cpp");
  if (!MakeGodHelp())
    return fail("/Adam/God/MakeGod.cpp");
  if (!LoadDocDefines())
    return fail("/Adam/ADefine.cpp");
  if (const auto *file=MakeGrStart(table,graphics))
    return fail(file);
  // The native window manager smooths the budget in Adam's HolyC storage.
  ode_alloced_factor_ptr = reinterpret_cast<COdeF64 *>(factor->data_addr);

  // The idle task was created before the compiler was loaded.
  CurrentCPU()->idle_task->hash_table->next = table;
  adam_source_table = table;
  adam_source_code = retained_code;
  SerialPutS("UnholyOS: Adam source ready, table ");
  SerialPutHex(reinterpret_cast<uintptr_t>(table));
  SerialPutS(", code bytes ");
  SerialPutHex(code_heap->used_u8s - code_used);
  SerialPutS(", data bytes ");
  SerialPutHex(data_heap == code_heap ? 0 : data_heap->used_u8s - data_used);
  SerialPutS(", retained code ");
  SerialPutHex(reinterpret_cast<uintptr_t>(adam_source_code));
  SerialPutS("\r\n");
  return true;
}
