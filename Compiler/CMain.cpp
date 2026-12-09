#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

extern "C" void PrintErrCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                            const uintptr_t *frame);

extern "C" char *ExtChgCpp(const char *name, const char *ext);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" int64_t LastFunCpp(int64_t argc, const uint64_t *argv);
extern "C" uint64_t FileWriteCpp(const char *name, const uint8_t *data,
                                 uint64_t size, uint64_t date, uint64_t attr);

struct CAOTImportExport
{
  CAOTImportExport *next;
  const void *symbol;
  char *name;
  size_t rip;
  int32_t addend;
  uint8_t type;
  bool imported;
  bool asm_fixup = false;
};

void AOTFill(CAOTBinBlk &block, const uint8_t *body)
{
  MemCpy(&block + 1, body, block.size);
}

CAOTBinBlk *AOTStore(CAOT &aot, const void *symbol, const char *name,
                     const uint8_t *body, size_t size, bool main, size_t align)
{
  size_t step = (size + align - 1) & ~(align - 1);
  if (size > INT32_MAX || step > INT32_MAX - aot.size)
    return nullptr;
  auto *block = reinterpret_cast<CAOTBinBlk *>(
      MAlloc(sizeof(CAOTBinBlk) + size, CurrentTask()->data_heap));
  if (!block)
    return nullptr;
  *block = {nullptr, symbol, name, aot.size, size, main};
  if (body)
    AOTFill(*block, body);
  if (aot.last)
    aot.last->next = block;
  else
    aot.first = block;
  aot.last = block;
  aot.size += step;
  return !aot.asm_unresolved || AOTAsmBind(aot, *block) ? block : nullptr;
}

bool AOTLabel(CAOT &aot, const void *symbol, const char *name, size_t rip)
{
  auto *block = reinterpret_cast<CAOTBinBlk *>(
      MAlloc(sizeof(CAOTBinBlk), CurrentTask()->data_heap));
  if (!block)
    return false;
  *block = {nullptr, symbol, name, rip, 0, false};
  if (aot.last)
    aot.last->next = block;
  else
    aot.first = block;
  aot.last = block;
  return true;
}

const CAOTBinBlk *AOTBinBlkFind(const CAOT &aot, const void *symbol)
{
  auto *block = aot.first;
  while (block && block->symbol != symbol)
    block = block->next;
  return block;
}

bool AOTRelAdd(CAOT &aot, size_t rip, const void *symbol, const char *name,
                uint8_t type, int32_t addend)
{
  auto *ie = reinterpret_cast<CAOTImportExport *>(
      MAlloc(sizeof(CAOTImportExport), CurrentTask()->data_heap));
  if (!ie)
    return false;
  auto *copy = name ? StrNew(name, CurrentTask()->data_heap) : nullptr;
  if (name && !copy) {
    Free(ie);
    return false;
  }
  *ie = {nullptr, symbol, copy, rip, addend, type, name != nullptr};
  if (aot.last_ie)
    aot.last_ie->next = ie;
  else
    aot.first_ie = ie;
  aot.last_ie = ie;
  return true;
}

void AOTAsmAbsOrder(CAOT &aot,CAOTImportExport *previous)
{
  auto **next=previous ? &previous->next : &aot.first_ie;
  auto *tail=previous;
  CAOTImportExport *first_abs=nullptr,*last_abs=nullptr;
  // AsmStoreNum pushes sites in source order. This assembler walks fixups
  // newest first, and Cmp reverses the absolute sites when it writes them.
  while (auto *ie=*next) {
    if (ie->type==IET_ABS_ADDR && !ie->symbol && !ie->imported) {
      *next=ie->next;
      ie->next=first_abs;
      first_abs=ie;
      if (!last_abs)
        last_abs=ie;
    } else {
      tail=ie;
      next=&ie->next;
    }
  }
  *next=first_abs;
  aot.last_ie=last_abs ? last_abs : tail;
}

bool AOTAsmImportAdd(CAsmSymbol &symbol, size_t rip, uint8_t type)
{
  auto *ie = reinterpret_cast<CAOTImportExport *>(
      MAlloc(sizeof(CAOTImportExport), CurrentTask()->data_heap));
  if (!ie)
    return false;
  // The assembler resolves the newest fixups first.
  *ie = {symbol.import_sites, nullptr, nullptr, rip, 0, type, true, true};
  symbol.import_sites = ie;
  return true;
}

bool AOTImportAdd(CAOT &aot, CHashSrcSym &sym, size_t rip, uint8_t type)
{
  auto *ie = reinterpret_cast<CAOTImportExport *>(
      MAlloc(sizeof(CAOTImportExport), CurrentTask()->data_heap));
  if (!ie)
    return false;
  *ie = {static_cast<CAOTImportExport *>(sym.ie_lst), nullptr, nullptr,
         rip, 0, type, true};
  sym.ie_lst = ie;
  aot.has_module_imports = true;
  return true;
}

CHashExport *AOTSystemSymbol(CAOT &aot, const char *name)
{
  auto *table = aot.glbl_hash_table;
  if (auto *entry = HashSingleTableFind(name, table, HTT_EXPORT_SYS_SYM))
    return reinterpret_cast<CHashExport *>(entry);
  auto *heap = CurrentTask()->data_heap;
  auto *entry = reinterpret_cast<CHashExport *>(CAlloc(sizeof(CHashExport), heap));
  if (!entry)
    return nullptr;
  auto &sym = entry->sym;
  sym.hash.str = StrNew(name, heap);
  if (!sym.hash.str) {
    Free(entry);
    return nullptr;
  }
  sym.hash.type = HTT_EXPORT_SYS_SYM | HTF_IMPORT | HTF_UNRESOLVED;
  HashAdd(&sym.hash, table);
  return entry;
}

static bool AOTAppendImports(CAOT &aot, const char *name, CAOTImportExport *first)
{
  first->name = StrNew(name, CurrentTask()->data_heap);
  if (!first->name)
    return false;
  if (aot.last_ie)
    aot.last_ie->next = first;
  else
    aot.first_ie = first;
  do {
    aot.last_ie = first;
    first = first->next;
  } while (first);
  return true;
}

bool AOTAsmImports(CAOT &aot, const CHashTable &table, CAsmSymbol *imports,
                   bool in_fun)
{
  if (!in_fun) {
    // A top-level IMPORT stays in the module table across asm blocks.
    for (auto *s = imports; s; s = s->import_next) {
      if (!s->import_sites)
        continue;
      auto *head = static_cast<CAOTImportExport *>(s->import_decl->ie_lst);
      while (auto *site = s->import_sites) {
        s->import_sites = site->next;
        site->next = head;
        head = site;
      }
      s->import_decl->ie_lst = head;
      aot.has_module_imports = true;
    }
    return true;
  }
  auto *symbol = imports;
  while (symbol && !symbol->import_sites)
    symbol = symbol->import_next;
  if (!symbol)
    return true;
  auto buckets = table;
  // CMain.HC::CmpJoin uses a smaller symbol table inside a function.
  buckets.mask = 127;
  struct CImportBucket {
    CAsmSymbol *first, *last;
  };
  const size_t count = buckets.mask + 1;
  auto *groups = reinterpret_cast<CImportBucket *>(
      CAlloc(count * sizeof(CImportBucket), CurrentTask()->data_heap));
  if (!groups)
    return false;
  for (; symbol; symbol = symbol->import_next) {
    if (!symbol->import_sites)
      continue;
    const auto index = HashBucketFindCpp(symbol->name, &buckets) - buckets.body;
    auto &group = groups[index];
    symbol->import_bucket_next = nullptr;
    if (group.last)
      group.last->import_bucket_next = symbol;
    else
      group.first = symbol;
    group.last = symbol;
  }
  bool okay = true;
  for (size_t i = 0; okay && i < count; ++i)
    for (auto *s = groups[i].first; s; s = s->import_bucket_next) {
      if (!AOTAppendImports(aot, s->name, s->import_sites)) {
        okay = false;
        break;
      }
      s->import_sites = nullptr;
    }
  Free(groups);
  return okay;
}

static bool AOTModuleImports(CAOT &aot, const CHashTable &table)
{
  if (!aot.has_module_imports)
    return true;
  for (int64_t i = 0; i <= table.mask; ++i)
    for (auto *entry = table.body[i]; entry; entry = entry->next) {
      if (!(entry->type & HTF_IMPORT) || !(entry->type & HTG_SRC_SYM))
        continue;
      auto &sym = *reinterpret_cast<CHashSrcSym *>(entry);
      auto *first = static_cast<CAOTImportExport *>(sym.ie_lst);
      if (!first)
        continue;
      if (entry->type & HTT_EXPORT_SYS_SYM) {
        // Deferred assembler fixups precede the code generator's sites.
        auto *calls = first;
        auto **site = &calls;
        CAOTImportExport *fixups = nullptr, *last_fixup = nullptr;
        while (*site) {
          auto *current = *site;
          if (!current->asm_fixup) {
            site = &current->next;
            continue;
          }
          *site = current->next;
          current->next = fixups;
          fixups = current;
          if (!last_fixup)
            last_fixup = current;
        }
        if (last_fixup)
          last_fixup->next = calls;
        first = fixups ? fixups : calls;
        sym.ie_lst = first;
      }
      const auto *name = sym.import_name ? sym.import_name : sym.hash.str;
      if (!AOTAppendImports(aot, name, first))
        return false;
      sym.ie_lst = nullptr;
    }
  return true;
}

bool AOTHeapGlblRefAdd(CAOTHeapGlbl &glbl, int64_t rip)
{
  auto *ref = reinterpret_cast<CAOTHeapGlblRef *>(
      MAlloc(sizeof(CAOTHeapGlblRef), CurrentTask()->data_heap));
  if (!ref)
    return false;
  *ref = {glbl.references, rip};
  glbl.references = ref;
  return true;
}

void AOTRelResolve(CAOT &aot, const void *before, const void *after)
{
  for (auto *ie = aot.first_ie; ie; ie = ie->next)
    if (ie->symbol == before) {
      ie->symbol = after;
      if (ie->name && ie->type == IET_IMM_I64) {
        // Bind a reference through a runtime header to the local definition.
        Free(ie->name);
        ie->name = nullptr;
        ie->type = IET_ABS_ADDR;
        ie->imported = false;
      }
    }
}

static bool CmpJoin(CCmpCtrl &cc, CAOT &aot)
{
  auto &task = *CurrentTask();
  CCmpState state{cc};
  cc.aot = &aot;
  aot.glbl_hash_table = cc.htc.glbl_hash_table;
  QueIns(cc, *task.last_cc);
  Lex(state);
  bool okay = true;
  while (okay && cc.token != TK_EOF) {
    uint8_t *machine;
    CRawType type;
    okay = LexStmt2Bin(state, machine, type) && !state.jit_exception;
  }
  if (okay)
    okay = AOTGlblsResolve(state, aot) &&
           AOTModuleImports(aot, *cc.htc.glbl_hash_table);
  else if (cc.error_cnt)
    LexPutPos(cc);
  aot.warning_cnt = cc.warning_cnt;
  QueRem(cc);
  return okay;
}

static void AOTDel(CAOT &aot, CHashTable *table)
{
  AOTAsmRefsDel(aot);
  while (aot.first) {
    auto *block = aot.first;
    aot.first = block->next;
    Free(block);
  }
  while (aot.first_ie) {
    auto *ie = aot.first_ie;
    aot.first_ie = ie->next;
    Free(ie->name);
    Free(ie);
  }
  while (aot.heap_glbls) {
    auto *glbl = aot.heap_glbls;
    aot.heap_glbls = glbl->next;
    while (glbl->references) {
      auto *ref = glbl->references;
      glbl->references = ref->next;
      Free(ref);
    }
    Free(glbl->str);
    Free(glbl);
  }
  if (table) {
    for (int64_t i = 0; i <= table->mask; i++)
      for (auto *entry = table->body[i]; entry; entry = entry->next)
        if (entry->type & HTT_FUN) {
          auto &fun = *reinterpret_cast<CHashFun *>(entry);
          // Internal declarations store an IC opcode, not allocated code.
          if (!(fun.cls.flags & (FF__EXTERN | FF_INTERNAL)))
            Free(fun.exe_addr);
          for (auto *member = fun.cls.member_lst_and_root; member;
               member = member->next)
            if (member->flags & MLF_STATIC)
              Free(member->static_data);
        }
  }
  HashTableDelCpp(table);
}

static uint8_t *PatchRecord(uint8_t *p, uint8_t type, uint32_t rip,
                            const char *name)
{
  *p++ = type;
  MemCpy(p, &rip, sizeof(rip));
  p += sizeof(rip);
  if (!name)
    name = "";
  size_t len = StrLen(name) + 1;
  MemCpy(p, name, len);
  return p + len;
}

static CBinFile *AOTBinMake(CAOT &aot, CHashTable &table)
{
  size_t patches = 1;
  bool has_exports = false;
  for (auto *b = aot.first; b; b = b->next) {
    if (b->name) {
      patches += 6 + StrLen(b->name);
      has_exports = true;
    }
    if (b->main)
      patches += 6;
  }
  uint32_t abs_count = 0;
  for (auto *ie = aot.first_ie; ie; ie = ie->next)
    if (ie->imported)
      patches += 6 + (ie->name ? StrLen(ie->name) : 0);
    else if (ie->type == IET_ABS_ADDR)
      abs_count++;
  if (abs_count)
    patches += 6 + sizeof(uint32_t) * size_t(abs_count);
  for (auto *glbl = aot.heap_glbls; glbl; glbl = glbl->next) {
    if (!glbl->references)
      continue;
    patches += 6 + StrLen(glbl->str) + sizeof(int64_t);
    for (auto *ref = glbl->references; ref; ref = ref->next)
      patches += sizeof(uint32_t);
  }

  size_t patch_offset = sizeof(CBinFile) + aot.size;
  size_t size = (patch_offset + patches + 15) & ~size_t{15};
  auto *bfh = reinterpret_cast<CBinFile *>(
      CAlloc(size, CurrentTask()->data_heap));
  if (!bfh)
    return nullptr;
  const size_t buckets = table.mask + 1;
  auto **exports = has_exports ? reinterpret_cast<CAOTBinBlk **>(
      CAlloc(buckets * sizeof(CAOTBinBlk *), CurrentTask()->data_heap)) : nullptr;
  if (has_exports && !exports) {
    Free(bfh);
    return nullptr;
  }
  *bfh = {0x1EEB, aot.max_align_bits, 0, BIN_SIGNATURE_VAL, aot.org,
          patch_offset, size};

  auto *base = reinterpret_cast<uint8_t *>(bfh + 1);
  auto *patch = base + aot.size;
  // KStart32 reads this record before the normal loader runs.
  if (abs_count) {
    patch = PatchRecord(patch, IET_ABS_ADDR, abs_count, nullptr);
    patch += size_t(abs_count) * sizeof(uint32_t);
    auto *dst = patch;
    // CMain.HC writes the absolute sites from a list built newest first.
    for (auto *ie = aot.first_ie; ie; ie = ie->next)
      if (!ie->imported && ie->type == IET_ABS_ADDR) {
        uint32_t offset = ie->rip;
        dst -= sizeof(offset);
        MemCpy(dst, &offset, sizeof(offset));
      }
  }
  for (auto *glbl = aot.heap_glbls; glbl; glbl = glbl->next) {
    if (!glbl->references)
      continue;
    auto *count_pos = patch + 1;
    patch = PatchRecord(patch, IET_DATA_HEAP, 0, glbl->str);
    MemCpy(patch, &glbl->size, sizeof(glbl->size));
    patch += sizeof(glbl->size);
    uint32_t count = 0;
    for (auto *ref = glbl->references; ref; ref = ref->next) {
      uint32_t rip = ref->rip;
      MemCpy(patch, &rip, sizeof(rip));
      patch += sizeof(rip);
      count++;
    }
    MemCpy(count_pos, &count, sizeof(count));
  }
  for (auto *b = aot.first; b; b = b->next) {
    MemCpy(base + b->rip, b + 1, b->size);
    if (b->name) {
      const auto bucket = HashBucketFindCpp(b->name, &table) - table.body;
      b->export_next = exports[bucket];
      exports[bucket] = b;
    }
  }
  // AsmResolve.HC walks buckets in order, with the newest name first.
  if (exports) {
    for (size_t i = 0; i < buckets; ++i)
      for (auto *b = exports[i]; b; b = b->export_next)
        patch = PatchRecord(patch, IET_REL32_EXPORT, b->rip, b->name);
    Free(exports);
  }
  for (auto *b = aot.first; b; b = b->next)
    if (b->main)
      patch = PatchRecord(patch, IET_MAIN, b->rip, nullptr);
  for (auto *ie = aot.first_ie; ie; ie = ie->next) {
    if (ie->imported) {
      patch = PatchRecord(patch, ie->type, ie->rip, ie->name);
    } else if (ie->type == IET_ABS_ADDR && !ie->symbol) {
      continue;
    } else {
      auto *target = AOTBinBlkFind(aot, ie->symbol);
      if (!target) {
        Free(bfh);
        return nullptr;
      }
      if (ie->type == IET_ABS_ADDR) {
        uint64_t offset = target->rip;
        MemCpy(base + ie->rip, &offset, sizeof(offset));
      } else {
        // A RIP-relative displacement stays valid when Load moves the image.
        const int64_t delta = int64_t(target->rip) -
                              int64_t(ie->rip+sizeof(uint32_t)) + ie->addend;
        if (delta<INT32_MIN || delta>INT32_MAX) {
          Free(bfh);
          return nullptr;
        }
        const int32_t disp = delta;
        MemCpy(base + ie->rip, &disp, sizeof(disp));
      }
    }
  }
  *patch = IET_END;
  return bfh;
}

extern "C" int64_t CmpCpp(const char *filename, const char *map_name,
                          const char *out_name, uint8_t mapfile_drv_let)
{
  auto *path = filename ? ExtDftCpp(filename, "PRJ.Z") : nullptr;
  auto *out = out_name ? ExtDftCpp(out_name, "BIN.Z")
                       : path ? ExtChgCpp(path, "BIN.Z") : nullptr;
  auto *table = path && out ? CmpAsmHashNew() : nullptr;
  if (table && !AdamAOTHeaders(table)) {
    HashTableDelCpp(table);
    table = nullptr;
  }
  const uint64_t arg = reinterpret_cast<uintptr_t>(path);
  auto *source = table ? MStrPrintCpp("#include \"%s\"", 1, &arg) : nullptr;
  CAOT aot;
  CBinFile *bfh = nullptr;
  uint64_t error = 0;
  auto *name=source ? StrNew(path,CurrentTask()->data_heap) : nullptr;
  if (auto *cc=name ? CmpCtrlNew(source,CCF_AOT_COMPILE|CCF_DONT_FREE_BUF,name,table)
                    : nullptr) {
    if (CmpJoin(*cc, aot))
      bfh = AOTBinMake(aot, *table);
    error = cc->error_cnt;
    CmpCtrlDelCpp(cc);
  }
  if (!error &&
      (!bfh || (map_name && !MapFileWrite(*table, map_name, mapfile_drv_let)) ||
       !FileWriteCpp(out, reinterpret_cast<uint8_t *>(bfh), bfh->file_size, 0, 0)))
    error = 1;
  uint64_t report[]{error, aot.warning_cnt, bfh ? aot.size : 0,
                    bfh ? bfh->file_size : 0};
  PrintCpp("Errs:%d Warns:%d Code:%X Size:%X\n", 4, report);
  Free(bfh);
  AOTDel(aot, table);
  Free(source);
  Free(out);
  Free(path);
  return error;
}

extern "C" bool ExeCmdLineRun(CCmpCtrl &cc,uint64_t &result,int64_t *exception,
                              bool lex_first)
{
  CCmpState state{cc};
  if (lex_first)
    Lex(state);
  const bool okay=ExeCmdLine(state,result);
  if (exception)
    *exception=state.jit_exception;
  return okay;
}

CExeResult ExePutS(const char *src, const char *filename, int64_t flags,
                   const CLexHashTableContext *htc)
{
  return ExePutSRetained(src, filename, flags, htc, nullptr);
}

CExeResult ExePutSRetained(const char *src, const char *filename, int64_t flags,
                           const CLexHashTableContext *htc, CExeCode **retained_code,
                           const CExeGlblAlias *glbl_alias)
{
  auto *task = CurrentTask();
  if (!CmpAsmHashLoad(task->hash_table))
    return {};
  auto *path=filename ? FileNameAbs(filename,*task) : nullptr;
  if (filename && !path)
    return {};
  if (!(flags&CCF_PMT))
    flags|=CCF_DONT_FREE_BUF;
  auto *cc=CmpCtrlNew(src,flags,path);
  if (!cc)
    return {};
  auto *head = reinterpret_cast<CCmpCtrl *>(&task->next_cc);
  CCmpState state{*cc};
  state.retained_code=retained_code;
  state.glbl_alias=glbl_alias;
  if (task->last_cc != head) {
    cc->opts = task->last_cc->opts;
    if (htc) {
      cc->flags = (cc->flags & ~CCF_ASM_EXPRESSIONS) |
                 (htc->old_flags & CCF_ASM_EXPRESSIONS);
      cc->htc = *htc;
    }
  }
  QueIns(*cc, *task->last_cc);
  Lex(state);
  uint64_t value;
  bool okay=ExeCmdLine(state,value);
  QueRem(*cc);
  const CExeResult result{okay ? value : 0,state.jit_exception,okay,
                          cc->error_cnt!=0};
  CmpCtrlDelCpp(cc);
  return result;
}

CExeResult ExeFile(const char *name, int64_t flags, const CExeGlblAlias *glbl_alias)
{
  auto *path = ExtDftCpp(name, "HC.Z");
  if (!path)
    return {};
  uint64_t arg = reinterpret_cast<uintptr_t>(path);
  auto *source = MStrPrintCpp("#include \"%s\";", 1, &arg);
  Free(path);
  if (!source)
    return {};
  auto result=ExePutSRetained(source,name,flags|CCF_DONT_FREE_BUF,nullptr,
                              nullptr,glbl_alias);
  Free(source);
  return result;
}

int64_t ExeAnswer(const CExeResult &result)
{
  constexpr int64_t brk = 0x6B61657242; // Break
  if (result.exception && result.exception != COMPILER_ERROR &&
      result.exception != brk)
    RethrowHolyC();
  return static_cast<int64_t>(result.value);
}

extern "C" int64_t ExePutSCpp(const char *src, const char *filename,
                              int64_t flags, const CLexHashTableContext *htc)
{
  return ExeAnswer(ExePutS(src,filename,flags|CCF_DONT_FREE_BUF,htc));
}

static CExeResult ExePrint(const char *fmt, int64_t argc, const uint64_t *argv)
{
  auto *source = StrPrintJoin(nullptr, fmt, argc, argv);
  if (!source)
    return {};
  auto result = ExePutS(source, nullptr, 0);
  Free(source);
  return result;
}

extern "C" int64_t ExePrintCpp(const char *fmt, int64_t argc,
                                const uint64_t *argv)
{
  return ExeAnswer(ExePrint(fmt, argc, argv));
}

extern "C" int64_t ExeFileCpp(const char *name, int64_t flags)
{
  return ExeAnswer(ExeFile(name, flags));
}

extern "C" int64_t RunFileCpp(const char *name, int64_t flags, int64_t argc,
                               const uint64_t *argv)
{
  ExeFileCpp(name, flags);
  return LastFunCpp(argc, argv);
}

static int64_t ExeAnswer2(const CExeResult &result)
{
  if (result.exception)
    RethrowHolyC();
  if (!result.okay)
    RaiseHolyC(COMPILER_ERROR);
  return static_cast<int64_t>(result.value);
}

extern "C" int64_t ExePutS2Cpp(const char *src, const char *filename,
                                int64_t flags)
{
  return ExeAnswer2(ExePutS(src,filename,flags|CCF_DONT_FREE_BUF));
}

extern "C" int64_t ExePrint2Cpp(const char *fmt, int64_t argc,
                                 const uint64_t *argv)
{
  return ExeAnswer2(ExePrint(fmt, argc, argv));
}

extern "C" int64_t ExeFile2Cpp(const char *name, int64_t flags)
{
  return ExeAnswer2(ExeFile(name, flags));
}

extern "C" int64_t RunFile2Cpp(const char *name, int64_t flags, int64_t argc,
                                const uint64_t *argv)
{
  ExeFile2Cpp(name, flags);
  return LastFunCpp(argc, argv);
}

extern "C" int64_t StreamExePrintCpp(const char *fmt, int64_t argc,
                                     const uint64_t *argv,
                                     const uintptr_t *frame)
{
  auto *task = CurrentTask();
  auto *cc = task->last_cc;
  if (cc == reinterpret_cast<CCmpCtrl *>(&task->next_cc)) {
    PrintErrCpp("Not Compiling\n", 0, nullptr, frame);
    return 0;
  }
  if (!(cc->flags & CCF_EXE_BLK)) {
    PrintErrCpp("StreamExePrint only allowed in AOT compiled #exe{} mode.\n", 0,
                nullptr, frame);
    RaiseHolyC(COMPILER_ERROR);
  }
  if (!cc->htc.next)
    return 0;
  auto *source = StrPrintJoin(nullptr, fmt, argc, argv);
  if (!source)
    return 0;
  auto result = ExePutS(source, nullptr, 0, cc->htc.next);
  Free(source);
  return ExeAnswer(result);
}

int64_t CInitStatus = 0;

extern "C" void CInitCpp()
{
  CInitStatus = -1;
  if (CmpLoadDefines() && AsmHashLoad())
    CInitStatus = 1;
}
