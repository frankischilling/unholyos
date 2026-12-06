#include "../Adam/DolDoc/DolDoc.hpp"
#include "../Adam/God/GodExt.hpp"
#include "../Adam/Gr/Gr.hpp"
#include "../Adam/Gr/GrGlbls.hpp"
#include "../Adam/Menu.hpp"
#include "../Compiler/CompilerA.hpp"
#include "KExts.hpp"
#include "KernelB.hpp"

struct CLoadImport
{
  CHashImport entry;
  CLoadedModule *module;
  size_t first, past;
};

struct CLoadRecord
{
  const uint8_t *raw, *offsets;
  const char *name;
  uint64_t bytes;
  uint32_t value;
  uint8_t type;
  uint8_t *storage;
  CHashExport *exported;
  CLoadImport *imported;
};

struct CLoadedModule
{
  uint8_t *image;
  CLoadRecord *records;
  size_t count, unresolved;
  bool owns_image, started;
};

static_assert(sizeof(CLoadRecord) == 64);
static_assert(offsetof(CLoadRecord, raw) == 0 &&
              offsetof(CLoadRecord, offsets) == 8 &&
              offsetof(CLoadRecord, name) == 16 &&
              offsetof(CLoadRecord, bytes) == 24 &&
              offsetof(CLoadRecord, value) == 32 &&
              offsetof(CLoadRecord, type) == 36 &&
              offsetof(CLoadRecord, storage) == 40 &&
              offsetof(CLoadRecord, exported) == 48 &&
              offsetof(CLoadRecord, imported) == 56);
static_assert(sizeof(CLoadedModule) == 40);
static_assert(offsetof(CLoadedModule, image) == 0 &&
              offsetof(CLoadedModule, records) == 8 &&
              offsetof(CLoadedModule, count) == 16 &&
              offsetof(CLoadedModule, unresolved) == 24 &&
              offsetof(CLoadedModule, owns_image) == 32 &&
              offsetof(CLoadedModule, started) == 33);

extern "C" void CallModuleMain(const uint8_t *entry);

static bool IsImport(uint8_t type)
{
  return type >= IET_REL_I0 && type <= IET_IMM_I64;
}

static bool IsExport(uint8_t type)
{
  return type >= IET_REL32_EXPORT && type <= IET_IMM64_EXPORT;
}

static bool IsHeap(uint8_t type)
{
  return type >= IET_CODE_HEAP && type <= IET_ZEROED_DATA_HEAP;
}

static unsigned ImportWidth(uint8_t type)
{
  return type < 4 ? 0 : 1U << (type / 2 - 2);
}

static uint64_t ReadWidth(const uint8_t *ptr, size_t width)
{
  uint64_t value = 0;
  MemCpy(&value, ptr, width);
  return value;
}

static bool LoadRecords(const uint8_t *image, const CBinFile &header,
                        CLoadRecord *records, size_t &count)
{
  size_t payload = header.patch_table_offset - BIN_HEADER_SIZE;
  auto *p = image + header.patch_table_offset;
  const auto *end = image + header.file_size;
  count = 0;
  bool in_import = false;
  while (p < end) {
    if (*p == IET_END)
      return true;
    if (end - p < 6)
      return false;
    CLoadRecord rec{};
    rec.raw = p;
    rec.type = *p++;
    rec.value = ReadWidth(p, sizeof(uint32_t));
    p += sizeof(uint32_t);
    rec.name = reinterpret_cast<const char *>(p);
    while (p < end && *p)
      p++;
    if (p == end)
      return false;
    p++;

    if (IsImport(rec.type)) {
      if ((!*rec.name && !in_import) || rec.value > payload ||
          ImportWidth(rec.type) > payload - rec.value)
        return false;
      in_import = true;
    } else {
      in_import = false;
      if (IsExport(rec.type)) {
        if (!*rec.name || (!(rec.type & 1) && rec.value > payload))
          return false;
      } else if (rec.type == IET_MAIN) {
        if (rec.value >= payload)
          return false;
      } else {
        if (rec.type != IET_ABS_ADDR && !IsHeap(rec.type))
          return false;
        size_t width = rec.type >= IET_DATA_HEAP ? 8 : 4;
        if (IsHeap(rec.type)) {
          if (size_t(end - p) < width)
            return false;
          rec.bytes = ReadWidth(p, width);
          if (rec.bytes >> (width * 8 - 1))
            return false;
          p += width;
        }
        if (rec.value > size_t(end - p) / sizeof(uint32_t))
          return false;
        rec.offsets = p;
        for (uint32_t i = 0; i < rec.value; i++) {
          size_t target = ReadWidth(p, sizeof(uint32_t));
          if (target > payload || width > payload - target)
            return false;
          p += sizeof(uint32_t);
        }
      }
    }
    if (records)
      records[count] = rec;
    count++;
  }
  return false;
}

static void LoadDiscard(CLoadedModule *module)
{
  if (module->records) {
    for (size_t i = 0; i < module->count; i++) {
      auto &rec = module->records[i];
      Free(rec.storage);
      HashDel(rec.exported ? &rec.exported->sym.hash : nullptr);
      HashDel(rec.imported ? &rec.imported->entry.sym.hash : nullptr);
    }
    Free(module->records);
  }
  if (module->owns_image)
    Free(module->image);
  Free(module);
}

static uint8_t *ModuleBase(const CLoadedModule &module)
{
  return module.image + BIN_HEADER_SIZE;
}

static bool LoadPrepare(CLoadedModule &module, CTask &task)
{
  for (size_t i = 0; i < module.count; i++) {
    auto &rec = module.records[i];
    if (IsHeap(rec.type)) {
      auto *hc = rec.type < IET_DATA_HEAP ? task.code_heap : task.data_heap;
      rec.storage = MAlloc(rec.bytes, hc);
      if (!rec.storage)
        return false;
      if (rec.type == IET_ZEROED_CODE_HEAP || rec.type == IET_ZEROED_DATA_HEAP)
        MemSet(rec.storage, 0, rec.bytes);
    }
    if ((IsExport(rec.type) || IsHeap(rec.type)) && *rec.name) {
      rec.exported = reinterpret_cast<CHashExport *>(
          MAlloc(sizeof(CHashExport), task.data_heap));
      if (!rec.exported)
        return false;
      MemSet(rec.exported, 0, sizeof(CHashExport));
      rec.exported->sym.hash.str = StrNew(rec.name, task.data_heap);
      if (!rec.exported->sym.hash.str)
        return false;
      rec.exported->sym.hash.type = HTT_EXPORT_SYS_SYM | HTF_IMM;
      rec.exported->val =
          IsHeap(rec.type) ? reinterpret_cast<uintptr_t>(rec.storage)
          : (rec.type & 1)
              ? rec.value
              : reinterpret_cast<uintptr_t>(ModuleBase(module) + rec.value);
    }
    if (IsImport(rec.type) && *rec.name) {
      rec.imported = reinterpret_cast<CLoadImport *>(
          MAlloc(sizeof(CLoadImport), task.data_heap));
      if (!rec.imported)
        return false;
      MemSet(rec.imported, 0, sizeof(CLoadImport));
      rec.imported->entry.sym.hash.str = StrNew(rec.name, task.data_heap);
      if (!rec.imported->entry.sym.hash.str)
        return false;
      rec.imported->entry.sym.hash.type = HTT_IMPORT_SYS_SYM;
      rec.imported->entry.module_base = ModuleBase(module);
      rec.imported->module = &module;
      rec.imported->first = i;
      size_t j = i + 1;
      while (j < module.count && IsImport(module.records[j].type) &&
             !*module.records[j].name)
        j++;
      rec.imported->past = j;
    }
  }
  return true;
}

static void LoadOneImport(const CLoadImport &import, uint64_t address)
{
  auto *base = import.entry.module_base;
  for (size_t i = import.first; i < import.past; i++) {
    const auto &rec = import.module->records[i];
    size_t width = ImportWidth(rec.type);
    auto *target = base + rec.value;
    uint64_t value =
        rec.type & 1 ? address
                     : address - reinterpret_cast<uintptr_t>(target) - width;
    MemCpy(target, &value, width);
  }
}

static CHash *FindLinkSymbol(const char *name, CHashTable *table)
{
  constexpr auto mask = HTT_EXPORT_SYS_SYM | HTT_FUN | HTT_GLBL_VAR;
  for (uint64_t instance = 1;; ++instance) {
    auto *entry = HashFind(name, table, mask, instance);
    if (!entry || !(entry->type & (HTF_IMPORT | HTF_UNRESOLVED)))
      return entry;
  }
}

static uint64_t LinkAddress(const CHash &symbol)
{
  if (symbol.type & HTT_FUN)
    return reinterpret_cast<uintptr_t>(
        reinterpret_cast<const CHashFun *>(&symbol)->exe_addr);
  if (symbol.type & HTT_GLBL_VAR)
    return reinterpret_cast<uintptr_t>(
        reinterpret_cast<const CHashGlblVar *>(&symbol)->data_addr);
  return reinterpret_cast<const CHashExport *>(&symbol)->val;
}

static void SysSymImportsResolve(const char *name, CHashTable *table)
{
  while (auto *entry = HashSingleTableFind(name, table, HTT_IMPORT_SYS_SYM)) {
    auto *symbol = FindLinkSymbol(name, table);
    if (!symbol)
      return;
    auto &import = *reinterpret_cast<CLoadImport *>(entry);
    LoadOneImport(import, LinkAddress(*symbol));
    import.module->unresolved--;
    entry->type = HTT_INVALID;
  }
}

extern "C" void SysSymImportsResolveCpp(const char *name, int64_t)
{
  if (name)
    SysSymImportsResolve(name, CurrentTask()->hash_table);
}

static void LoadPass1(CLoadedModule &module, CHashTable *table, unsigned flags)
{
  auto *base = ModuleBase(module);
  for (size_t i = 0; i < module.count; i++) {
    auto &rec = module.records[i];
    if (rec.exported) {
      HashAdd(&rec.exported->sym.hash, table);
      rec.exported = nullptr;
      if (IsExport(rec.type))
        SysSymImportsResolve(rec.name, table);
    }
    if (rec.imported) {
      if (auto *entry = FindLinkSymbol(rec.name, table)) {
        LoadOneImport(*rec.imported, LinkAddress(*entry));
        HashDel(&rec.imported->entry.sym.hash);
      } else {
        HashAdd(&rec.imported->entry.sym.hash, table);
        module.unresolved++;
        if (!(flags & LDF_SILENT)) {
          SerialPutS("Unresolved Reference:");
          SerialPutS(rec.name);
          SerialPutS("\r\n");
        }
      }
      rec.imported = nullptr;
    }
    if (rec.offsets && (rec.type != IET_ABS_ADDR || !(flags & LDF_NO_ABSS))) {
      size_t width = rec.type >= IET_DATA_HEAP ? 8 : 4;
      uint64_t addend = reinterpret_cast<uintptr_t>(
          rec.type == IET_ABS_ADDR ? base : rec.storage);
      for (uint32_t j = 0; j < rec.value; j++) {
        auto *dest = base + ReadWidth(rec.offsets + size_t{j} * 4, 4);
        uint64_t value = ReadWidth(dest, width) + addend;
        MemCpy(dest, &value, width);
      }
    }
  }
}

extern "C" void LoadPass2Cpp(const uint8_t *src, uint8_t *module_base, int64_t)
{
  while (uint8_t etype = *src++) {
    uint64_t i = ReadWidth(src, sizeof(uint32_t));
    src += sizeof(uint32_t);
    auto *st_ptr = reinterpret_cast<const char *>(src);
    src += StrLen(st_ptr) + 1;
    switch (etype) {
    case IET_MAIN:
      if (auto target = reinterpret_cast<uintptr_t>(module_base) + i)
        CallModuleMain(reinterpret_cast<const uint8_t *>(target));
      break;
    case IET_ABS_ADDR:
      src += sizeof(uint32_t) * i;
      break;
    case IET_CODE_HEAP:
    case IET_ZEROED_CODE_HEAP:
      src += 4 + sizeof(uint32_t) * i;
      break;
    case IET_DATA_HEAP:
    case IET_ZEROED_DATA_HEAP:
      src += 8 + sizeof(uint32_t) * i;
      break;
    }
  }
}

bool LoadPass2(CLoadedModule &module)
{
  module.started = true;
  auto offset = ReadWidth(module.image + offsetof(CBinFile, patch_table_offset),
                          sizeof(uint64_t));
  LoadPass2Cpp(module.image + offset, ModuleBase(module), 0);
  return true;
}

static uintptr_t CompilerExport(const CLoadedModule &module, const char *name,
                                size_t size, size_t payload)
{
  uintptr_t result = 0;
  for (size_t i = 0; i < module.count; ++i) {
    const auto &record = module.records[i];
    if ((!IsExport(record.type) && !IsHeap(record.type)) ||
        StrCmpCpp(reinterpret_cast<const uint8_t *>(record.name),
                  reinterpret_cast<const uint8_t *>(name)))
      continue;
    if (result ||
        (record.type != IET_REL32_EXPORT && record.type != IET_REL64_EXPORT) ||
        record.value > payload || size > payload - record.value)
      return 0;
    result = reinterpret_cast<uintptr_t>(ModuleBase(module) + record.value);
  }
  return result;
}

bool LoadCompilerImports(CLoadedModule &module, const int64_t *&status)
{
  status = nullptr;
  if (!module.image || !module.records || module.unresolved || module.started)
    return false;
  CBinFile header;
  MemCpy(&header, module.image, sizeof(header));
  if (header.patch_table_offset < sizeof(header) ||
      header.patch_table_offset >= header.file_size)
    return false;
  size_t payload = header.patch_table_offset - sizeof(header);
  if (payload > UINTPTR_MAX - reinterpret_cast<uintptr_t>(ModuleBase(module)))
    return false;

  CCompilerImports imports{};
#define COMPILER_BIND(name)                                                    \
  do {                                                                         \
    imports.name = reinterpret_cast<decltype(imports.name)>(                   \
        CompilerExport(module, "__unholyos_sysv." #name, 1, payload));         \
    if (!imports.name)                                                         \
      return false;                                                            \
  } while (false)
  COMPILER_BIND(AsmHashLoad);
  COMPILER_BIND(LexStmt2Bin);
  COMPILER_BIND(ExePutS);
  COMPILER_BIND(ClassMemberLstDel);
  COMPILER_BIND(CmpAsmHashLoad);
  COMPILER_BIND(LexSourceInit);
  COMPILER_BIND(LexSourceDel);
  COMPILER_BIND(Lex);
  COMPILER_BIND(LexTypedExpression2Bin);
  COMPILER_BIND(MemberMetaDataCpp);
  COMPILER_BIND(AsmHashFind);
  COMPILER_BIND(CmpAsmHashNew);
  COMPILER_BIND(LexAttachDoc);
  COMPILER_BIND(LexRaw);
  COMPILER_BIND(LexExpression2Bin);
  COMPILER_BIND(ExeFile);
  COMPILER_BIND(LexExceptReport);
  COMPILER_BIND(EdCodeToolsCpp);
  COMPILER_BIND(DocSpriteResourceCpp);
  COMPILER_BIND(DocKeyCommandCpp);
  COMPILER_BIND(DocPlainToggleCpp);
  COMPILER_BIND(DocPickNameCpp);
  COMPILER_BIND(EdInsWidgetWizCpp);
  COMPILER_BIND(MakeAdam);
  COMPILER_BIND(DocRecalcHexCpp);
  COMPILER_BIND(DocHexXYCpp);
  COMPILER_BIND(EdHexInsCpp);
  COMPILER_BIND(DocDump);
  COMPILER_BIND(MakeHome);
  COMPILER_BIND(CmpCtrlNew);
  COMPILER_BIND(CmpCtrlDelCpp);
  COMPILER_BIND(ExeCmdLineRun);
  COMPILER_BIND(MenuParseCpp);
#undef COMPILER_BIND

  auto cmp_addr = CompilerExport(module, "cmp", sizeof(CCmpGlbls), payload);
  if (cmp_addr % alignof(CCmpGlbls))
    return false;
  imports.cmp = reinterpret_cast<const CCmpGlbls *>(cmp_addr);
  auto address = CompilerExport(module, "__unholyos_compiler.CInitStatus",
                                sizeof(int64_t), payload);
  if (!address || address % alignof(int64_t) ||
      ReadWidth(reinterpret_cast<const uint8_t *>(address), sizeof(int64_t)) ||
      !CompilerImportsPublish(imports))
    return false;
  status = reinterpret_cast<const int64_t *>(address);
  return true;
}

enum CLoadError : uint8_t
{
  LOAD_OK,
  LOAD_BAD_IMAGE,
  LOAD_NO_MEMORY
};

static char *LoadModuleName(const char *path, CHeapCtrl *hc)
{
  auto *name = StrNew(path, hc);
  if (name)
    if (auto *dot = FileExtDot(name))
      name[dot - name] = 0;
  return name;
}

static CLoadedModule *LoadImage(uint8_t *&input, size_t size, const char *path,
                                CTask &task, unsigned flags, uintptr_t bfh_addr,
                                CLoadError &error)
{
  error = LOAD_BAD_IMAGE;
  CBinFile header;
  if (!input || size < sizeof(header) || size > PTRDIFF_MAX)
    return nullptr;
  MemCpy(&header, input, sizeof(header));
  size_t count;
  if (header.bin_signature != BIN_SIGNATURE_VAL || header.file_size != size ||
      header.patch_table_offset < sizeof(header) ||
      header.patch_table_offset >= size || header.module_align_bits >= 63 ||
      !LoadRecords(input, header, nullptr, count) ||
      count > SIZE_MAX / sizeof(CLoadRecord))
    return nullptr;
  if (bfh_addr == INVALID_PTR)
    bfh_addr = header.org;
  if (bfh_addr != INVALID_PTR && size > UINTPTR_MAX - bfh_addr)
    return nullptr;

  error = LOAD_NO_MEMORY;
  auto *module = reinterpret_cast<CLoadedModule *>(
      CAlloc(sizeof(CLoadedModule), task.data_heap));
  if (!module)
    return nullptr;

  bool retained = false;
  if (bfh_addr == INVALID_PTR) {
    size_t align = size_t{1} << header.module_align_bits;
    if (task.code_heap == task.data_heap && align <= 8) {
      module->image = input;
      retained = true;
    } else {
      size_t misalignment = (0 - sizeof(header)) & (align - 1);
      if (align < 16)
        align = 16;
      module->owns_image = true;
      module->image = MAllocAligned(size, align, task.code_heap, misalignment);
      if (!module->image) {
        LoadDiscard(module);
        return nullptr;
      }
    }
  } else {
    module->image = reinterpret_cast<uint8_t *>(bfh_addr);
  }
  module->records = reinterpret_cast<CLoadRecord *>(
      MAlloc(count * sizeof(CLoadRecord), task.data_heap));
  if (!module->records) {
    LoadDiscard(module);
    return nullptr;
  }
  if (!LoadRecords(input, header, module->records, module->count)) {
    error = LOAD_BAD_IMAGE;
    LoadDiscard(module);
    return nullptr;
  }
  if (!LoadPrepare(*module, task)) {
    LoadDiscard(module);
    return nullptr;
  }

  CHashGeneric *entry = nullptr;
  if (path) {
    auto *name = LoadModuleName(path, task.data_heap);
    if (!name) {
      LoadDiscard(module);
      return nullptr;
    }
    if (*name) {
      entry = reinterpret_cast<CHashGeneric *>(
          CAlloc(sizeof(CHashGeneric), task.data_heap));
      if (!entry) {
        Free(name);
        LoadDiscard(module);
        return nullptr;
      }
      entry->hash.str = name;
      entry->hash.type = HTT_MODULE | HTF_PUBLIC;
      entry->user_data0 = reinterpret_cast<uintptr_t>(module->image);
    } else
      Free(name);
  }
  // Prepare all allocations before writing caller-owned memory or retaining
  // the input. A failed preparation leaves that input with the caller.
  if (!retained)
    MemCpy(module->image, input, size);
  for (size_t i = 0; i < module->count; i++) {
    auto &rec = module->records[i];
    rec.raw = module->image + (rec.raw - input);
    rec.name = reinterpret_cast<const char *>(rec.raw + 1 + sizeof(rec.value));
    if (rec.offsets)
      rec.offsets = module->image + (rec.offsets - input);
    if (rec.imported)
      rec.imported->entry.module_header_entry = rec.raw;
  }
  if (retained)
    module->owns_image = true;
  else
    Free(input);
  input = nullptr;
  error = LOAD_OK;
  if (entry)
    HashAdd(&entry->hash, task.hash_table);
  LoadPass1(*module, task.hash_table, flags);
  if (!(flags & LDF_JUST_LOAD))
    LoadPass2(*module);
  return module;
}

CLoadedModule *Load(const CDrv &dv, const char *path, CTask &task,
                    unsigned flags)
{
  bool extension = false;
  size_t length = 0;
  for (; path[length]; length++) {
    if (path[length] == '/')
      extension = false;
    else if (path[length] == '.')
      extension = true;
  }
  uint8_t *with_extension = nullptr;
  if (!extension) {
    constexpr char suffix[] = ".BIN";
    with_extension = MAlloc(length + sizeof(suffix), task.data_heap);
    if (!with_extension)
      return nullptr;
    MemCpy(with_extension, path, length);
    MemCpy(with_extension + length, suffix, sizeof(suffix));
    path = reinterpret_cast<const char *>(with_extension);
  }
  size_t size;
  auto *data = FileRead(dv, path, size, task.data_heap);
  CLoadError error;
  auto *module =
      data ? LoadImage(data, size, path, task, flags, INVALID_PTR, error)
           : nullptr;
  Free(data);
  Free(with_extension);
  return module;
}

extern "C" CBinFile *LoadCpp(const char *filename, int64_t ld_flags,
                             CBinFile *bfh_addr)
{
  auto &task = *CurrentTask();
  auto *fbuf = ExtDftCpp(filename, "BIN.Z");
  if (!fbuf)
    return nullptr;
  size_t size;
  auto *data = FileReadCpp(fbuf, &size, nullptr);
  if (!data) {
    Free(fbuf);
    return nullptr;
  }
  auto *absname = FileNameAbs(fbuf, task);
  Free(fbuf);
  if (!absname) {
    Free(data);
    return nullptr;
  }
  const char *path =
      *absname && absname[1] == ':' && absname[2] ? absname + 2 : nullptr;
  CLoadError error;
  auto *module =
      LoadImage(data, size, path, task, static_cast<unsigned>(ld_flags),
                reinterpret_cast<uintptr_t>(bfh_addr), error);
  Free(data);
  Free(absname);
  if (error == LOAD_BAD_IMAGE)
    RaiseHolyC(0x6C75646F4D6E6942ULL); // BinModul
  return module ? reinterpret_cast<CBinFile *>(module->image) : nullptr;
}
