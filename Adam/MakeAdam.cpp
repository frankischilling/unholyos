#include "../Kernel/KernelB.hpp"
#include "../Compiler/CompilerA.hpp"
#include "AMathODE.hpp"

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

// The original MakeAdam.HC also loads graphics, DolDoc and the remaining
// Adam subsystems. Compile the implemented original sources in
// their reference order before starting the native desktop providers.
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

  auto fail = [&](const char *file) {
    // No child may inherit partially initialized compiler symbols.
    task->hash_table = kernel;
    task->last_fun = old_fun;
    AdamSourceDel(table, kernel);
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

  constexpr const char *ode_source = "/Adam/AMathODE.HC";
  constexpr const char *sprite_source = "/Adam/Gr/GrInitA.HC";
  const char *files[]{"/Adam/AExts.HC", "/Adam/AMath.HC", "/Adam/Training.HC",
                      "/Adam/AMem.HC", "/Adam/TaskRep.HC", ode_source,
                      sprite_source, "/Adam/Gr/Gr.HH", "/Adam/Gr/GrExt.HC"};
  for (const char *file : files) {
    SerialPutS("UnholyOS: loading Adam source ");
    SerialPutS(file);
    SerialPutS("\r\n");
    // Required startup files must exist even though an ordinary HolyC
    // include of a missing file is treated as empty by the reference lexer.
    auto *source = FileReadCpp(file, nullptr, nullptr);
    CExeResult result{};
    if (source) {
      Free(source);
      const uint64_t name = reinterpret_cast<uintptr_t>(file);
      auto *program = MStrPrintCpp(
          "#exe {Option(OPTf_WARN_PAREN,ON);Option(OPTf_WARN_DUP_TYPES,ON);}\n"
          "#include \"%s\";", 1, &name);
      if (program) {
        result = ExePutS(program, file, 0);
        Free(program);
      }
    }
    if (!result.okay || result.exception)
      return fail(file);
  }
  if (!GrInitListsReady(table))
    return fail(sprite_source);

  auto *factor = reinterpret_cast<CHashGlblVar *>(
      HashSingleTableFind("ode_alloced_factor", table, HTT_GLBL_VAR));
  if (!factor || !factor->data_addr || factor->size != int64_t(sizeof(COdeF64)) ||
      ClassRawType(*factor->var_class) != RT_F64)
    return fail(ode_source);
  // The native window manager smooths the budget in Adam's HolyC storage.
  ode_alloced_factor_ptr = reinterpret_cast<COdeF64 *>(factor->data_addr);

  // The idle task was created before the compiler was loaded.
  CurrentCPU()->idle_task->hash_table->next = table;
  SerialPutS("UnholyOS: Adam source ready, table ");
  SerialPutHex(reinterpret_cast<uintptr_t>(table));
  SerialPutS(", code bytes ");
  SerialPutHex(code_heap->used_u8s - code_used);
  SerialPutS(", data bytes ");
  SerialPutHex(data_heap == code_heap ? 0 : data_heap->used_u8s - data_used);
  SerialPutS("\r\n");
  return true;
}
