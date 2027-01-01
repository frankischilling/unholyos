#include "BootProbe.hpp"
#include "../Kernel/KernelB.UHPP"
#include "../Kernel/KExts.UHPP"
#include "../Compiler/CompilerA.UHPP"

void BootProgramStart(const char *path)
{
  BootSerialReport("executing ");
  SerialPutS(path);
  SerialPutS("\r\n");
}

void BootProgramFinish(const char *path,uint64_t checks)
{
  BootSerialReport("finished ");
  SerialPutS(path);
  BootHexLast(", checks ",checks);
}

// The test DVD carries a common list of optional programs. On a drive
// with a small cache, probing a missing name can reread the entire root.
// A set bit only means "try the lookup". The normal path still decides
// whether the file exists and executes it from the mounted drive.
static constexpr unsigned probe_bits=10;
static uint64_t probe_names[(1U<<probe_bits)/64];
static const CDrv *probe_dvd;

static unsigned BootProbeBit(const char *name)
{
  // The common Probe.HC suffix leaves very little variety in the low bits.
  return (HashStrCpp(name)*0x9E3779B97F4A7C15ULL)>>(64-probe_bits);
}

void BootProbeIndex(const CDrv *dv)
{
  probe_dvd=nullptr;
  if (!dv || dv->fs_type!=FSt_REDSEA || !dv->bd || dv->bd->type!=BDT_ATAPI ||
      !(dv->bd->flags&BDF_READ_ONLY) || (dv->bd->flags&BDF_READ_ONLY_OVERRIDE))
    return;
  if (dv->root_clus<dv->data_area || dv->root_clus<=0 ||
      uint64_t(dv->root_clus)>UINT64_MAX/BLK_SIZE-64)
    return;
  CDiskLock lock(*const_cast<CDrv *>(dv),CDiskLock::Mode::Ownership);
  CRedSeaDirEntry entries[BLK_SIZE/sizeof(CRedSeaDirEntry)];
  const uint64_t root=dv->root_clus;
  MemSet(probe_names,0,sizeof(probe_names));
  for (uint64_t block=0,count=1;block<count;block++) {
    if (!DrvReadBytes(*dv,reinterpret_cast<uint8_t *>(entries),(root+block)*BLK_SIZE,BLK_SIZE))
      return;
    if (!block) {
      const auto bytes=entries[0].size;
      if (!bytes || bytes%BLK_SIZE || bytes>64*BLK_SIZE ||
          root+bytes/BLK_SIZE>uint64_t(dv->drv_offset)+dv->size)
        return;
      count=bytes/BLK_SIZE;
      // RedSeaFileFind supplies the first entry's name in memory.
      entries[0].name[0]='.';
      entries[0].name[1]=0;
    }
    for (const auto &entry:entries) {
      if (!*entry.name) {
        probe_dvd=dv;
        return;
      }
      if (entry.name[CDIR_FILENAME_LEN-1])
        return;
      const auto bit=BootProbeBit(entry.name);
      probe_names[bit/64]|=uint64_t(1)<<(bit%64);
    }
  }
  probe_dvd=dv;
}

static bool BootProbePossible(const CDrv &dv,const char *path)
{
  if (&dv!=probe_dvd || *path!='/')
    return true;
  for (auto *p=path+1;*p;p++)
    if (*p=='/')
      return true;
  const auto bit=BootProbeBit(path+1);
  return (probe_names[bit/64]>>(bit%64))&1;
}

bool BootProbeExists(const CDrv &dv,const char *path)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  return BootProbePossible(dv,path) && RedSeaFileLookup(dv,path,false,false,entry,prefix);
}

CExeResult BootFileProgramReport(const CDrv &dv, const char *path)
{
  if (!BootProbeExists(dv,path))
    return {};
  BootProgramStart(path);
  auto run=ExeFile(path);
  BootProgramFinish(path,run.okay);
  return run;
}

void BootGuestFileReport(const CDrv &ram, const char *path)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!RedSeaFileLookup(ram, path, false, false, entry, prefix))
    return;
  SerialPutS("UnholyOS: guest file ");
  SerialPutS(path);
  SerialPutS(", address ");
  SerialPutHex(reinterpret_cast<uintptr_t>(ram.bd->RAM_dsk) +
               entry.clus * BLK_SIZE);
  SerialPutS(", size ");
  SerialPutHex(entry.size);
  SerialPutS("\r\n");
}

bool BootCompileModule(const char *source,const char *path)
{
  const uint64_t paths[]{reinterpret_cast<uintptr_t>(source),reinterpret_cast<uintptr_t>(path)};
  auto *compile=StrPrintJoin(nullptr,"Cmp(\"::%s\",,\"B:%s\");",2,paths);
  if (!compile)
    return false;
  auto compiled=ExePutS(compile,nullptr,0);
  Free(compile);
  return compiled.okay && !compiled.value;
}

// Record probes compare the JIT definitions with the loaded module. Keep
// those definitions, but let each file declare its own compiler imports.
static bool BootRecordSource(const CDrv &dvd,CTask &task,const char *source)
{
  auto *table=HashTableNew(256,task.data_heap);
  if (!table)
    return false;
  table->next=task.hash_table;
  task.hash_table=table;
  bool okay=BootFileProgramReport(dvd,source).okay;
  task.hash_table=table->next;
  for (int64_t i=0;i<=table->mask;i++) {
    auto **link=&table->body[i];
    // HashAdd prepends. Reverse the retained entries to preserve shadowing.
    CHash *keep=nullptr;
    while (auto *h=*link) {
      if (h->type&HTT_FUN) {
        auto *f=reinterpret_cast<CHashFun *>(h);
        auto addr=HashFunAddr(HashFind(h->str,task.hash_table,HTT_FUN|HTT_EXPORT_SYS_SYM));
        if (addr && addr==reinterpret_cast<uintptr_t>(f->exe_addr) && f!=task.last_fun) {
          link=&h->next;
          continue;
        }
      }
      *link=h->next;
      h->next=keep;
      keep=h;
    }
    while (keep) {
      auto *next=keep->next;
      HashAdd(keep,task.hash_table);
      keep=next;
    }
  }
  HashTableDelCpp(table);
  return okay;
}

void BootSourceModuleReport(const CDrv &dvd, CTask &task, const char *source,bool separate)
{
  bool ran=separate ? BootRecordSource(dvd,task,source) : BootFileProgramReport(dvd,source).okay;
  if (!ran)
    return;
  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  const char *file=source;
  for (auto *p=source;*p;p++)
    if (*p=='/')
      file=p;
  const auto *dot=FileExtDot(file);
  char path[CDIR_FILENAME_LEN+1];
  constexpr char suffix[]=".BIN.Z";
  if (!dot || size_t(dot-file)+sizeof(suffix)>sizeof(path))
    return;
  MemCpy(path,file,dot-file);
  MemCpy(path+(dot-file),suffix,sizeof(suffix));
  if (!BootCompileModule(source,path))
    return;
  BootProgramStart(path);
  auto *mod = Load(*ram, path, task, LDF_JUST_LOAD);
  bool okay = mod && LoadPass2(*mod);
  BootProgramFinish(path,okay);
  if (okay)
    BootGuestFileReport(*ram, path);
}

CHashImport *BootPendingImport(CTask &task, const char *module_name,
                               const char *name)
{
  auto *module = reinterpret_cast<CHashGeneric *>(
      HashSingleTableFind(module_name, task.hash_table, HTT_MODULE));
  auto *pending = reinterpret_cast<CHashImport *>(
      HashSingleTableFind(name, task.hash_table, HTT_IMPORT_SYS_SYM));
  if (!module || !module->user_data0 || !pending)
    return nullptr;
  auto *image = reinterpret_cast<const uint8_t *>(module->user_data0);
  CBinFile header;
  MemCpy(&header, image, sizeof(header));
  if (pending->module_base != image + sizeof(header) ||
      pending->module_header_entry < image + header.patch_table_offset ||
      pending->module_header_entry > image + header.file_size - 6)
    return nullptr;
  return pending;
}

void BootModuleReport(const CDrv &dv, CTask &task)
{
  auto *caller = Load(dv, "/LoadCaller.BIN", task, LDF_JUST_LOAD);
  if (!caller || !BootPendingImport(task, "/LoadCaller", "LoadProbe"))
    return;
  if (!Load(dv, "/LoadProbe", task) ||
      HashSingleTableFind("LoadProbe", task.hash_table, HTT_IMPORT_SYS_SYM) ||
      !LoadPass2(*caller))
    return;
  const char *names[]{"LoadProbeValue", "LoadCallerValue", "LoadProbeAddress",
                      "LoadProbe",      "LoadProbeDate",   "LoadProbeCopyEnd",
                      "LoadProbeHeap"};
  uint64_t value[sizeof(names) / sizeof(names[0])];
  for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    auto *entry = HashFind(names[i], task.hash_table, HTT_EXPORT_SYS_SYM);
    if (!entry)
      return;
    value[i] = reinterpret_cast<CHashExport *>(entry)->val;
  }
  uint64_t probe, called, address, date, end, expected_date, heap_value;
  MemCpy(&probe, reinterpret_cast<const void *>(value[0]), sizeof(probe));
  MemCpy(&called, reinterpret_cast<const void *>(value[1]), sizeof(called));
  MemCpy(&address, reinterpret_cast<const void *>(value[2]), sizeof(address));
  MemCpy(&date, reinterpret_cast<const void *>(value[4]), sizeof(date));
  MemCpy(&end, reinterpret_cast<const void *>(value[5]), sizeof(end));
  MemCpy(&heap_value, reinterpret_cast<const void *>(value[6]),
         sizeof(heap_value));
  MemCpy(&expected_date, SYS_COMPILE_TIME, sizeof(expected_date));
  auto *registered = HashFind("/LoadProbe", task.hash_table, HTT_MODULE);
  if (!registered)
    return;
  uintptr_t header = reinterpret_cast<CHashGeneric *>(registered)->user_data0;
  SerialPutS("UnholyOS: TOSB probe ");
  SerialPutHex(probe);
  SerialPutS(", caller ");
  SerialPutHex(called);
  SerialPutS(", relocated ");
  SerialPutHex(address == value[3]);
  SerialPutS(", aligned ");
  SerialPutHex(((header + BIN_HEADER_SIZE) & 127) == 0);
  SerialPutS(", kernel copy ");
  SerialPutHex(date == expected_date && end == value[4] + sizeof(date));
  SerialPutS(", heap value ");
  SerialPutHex(heap_value);
  SerialPutS(", heap address ");
  SerialPutHex(value[6]);
  SerialPutS("\r\n");
}

void BootLateImportReport(const CDrv &dv, CTask &task)
{
  CRedSeaDirEntry file;
  // The common raw-pass probe must start with this import unresolved.
  if (RedSeaFileFind(dv, dv.root_clus, "LoadPass2Probe.HC", file, FUF_JUST_FILES) ||
      !RedSeaFileFind(dv, dv.root_clus, "LateImportConsumer.BIN", file, FUF_JUST_FILES))
    return;
  struct CImage
  {
    uintptr_t header, base, end, image_end, count, call;
  } first{}, provider{}, second{};
  auto inside = [](const CImage &s, uintptr_t address, size_t size) {
    return address >= s.base && address <= s.end && size <= s.end - address;
  };
  auto image = [&](CImage &s, const char *name) {
    auto *module = reinterpret_cast<CHashGeneric *>(
        HashSingleTableFind(name, task.hash_table, HTT_MODULE));
    if (!module || !module->user_data0)
      return false;
    s.header = module->user_data0;
    CBinFile header;
    MemCpy(&header, reinterpret_cast<const void *>(s.header), sizeof(header));
    if (header.bin_signature != BIN_SIGNATURE_VAL ||
        header.org != INVALID_PTR ||
        header.patch_table_offset < sizeof(header) ||
        header.patch_table_offset >= header.file_size ||
        header.file_size > UINTPTR_MAX - s.header)
      return false;
    s.base = s.header + sizeof(header);
    s.end = s.header + header.patch_table_offset;
    s.image_end = s.header + header.file_size;
    return true;
  };
  auto exports = [&](CImage &s) {
    auto *count = reinterpret_cast<CHashExport *>(HashSingleTableFind(
        "LateImportCount", task.hash_table, HTT_EXPORT_SYS_SYM));
    auto *call = reinterpret_cast<CHashExport *>(HashSingleTableFind(
        "LateImportCall", task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!count || !call || !inside(s, count->val, 8) ||
        !inside(s, call->val, 1) || (count->val & 7))
      return false;
    s.count = count->val;
    s.call = call->val;
    return true;
  };
  auto pending_count = [&] {
    uint64_t count = 0;
    while (HashSingleTableFind("LateImportTarget", task.hash_table,
                               HTT_IMPORT_SYS_SYM, count + 1))
      ++count;
    return count;
  };
  auto value = [](uintptr_t address) {
    uint64_t result;
    MemCpy(&result, reinterpret_cast<const void *>(address), sizeof(result));
    return result;
  };
  auto resolved = [&](const CImage &s, uintptr_t site, uintptr_t target) {
    if (!inside(s, site, 4) || site <= s.base ||
        *reinterpret_cast<const uint8_t *>(site - 1) != 0xE8)
      return false;
    int32_t displacement;
    MemCpy(&displacement, reinterpret_cast<const void *>(site),
           sizeof(displacement));
    return site + 4 + displacement == target;
  };
  uint64_t checks = 0, default_count = 0, pending_default = 0, repeat_count = 0;
  uint64_t pending_repeat = 0, resolved_count = 0, pending_resolved = 0,
           result = 0;
  uint64_t again_count = 0, just_count = 0, pass1 = 0, pass2 = 0;
  auto run = [&] {
    auto *initial = Load(dv, "/LateImportConsumer.BIN", task, LDF_SILENT);
    if (!initial || !image(first, "/LateImportConsumer"))
      return;
    checks |= 1;
    if (!exports(first))
      return;
    default_count = value(first.count);
    pending_default = pending_count();
    if (default_count == 1)
      checks |= 2;
    auto *pending =
        BootPendingImport(task, "/LateImportConsumer", "LateImportTarget");
    if (!pending || pending_default != 1)
      return;
    const auto *record = pending->module_header_entry;
    if (reinterpret_cast<uintptr_t>(record) > first.image_end - 22 ||
        *record != IET_REL_I32 ||
        StrCmpCpp(record + 5,
                  reinterpret_cast<const uint8_t *>("LateImportTarget")))
      return;
    uint32_t offset;
    MemCpy(&offset, record + 1, sizeof(offset));
    const auto site = first.base + offset;
    if (!inside(first, site, 4))
      return;
    checks |= 4;
    if (!LoadPass2(*initial))
      return;
    repeat_count = value(first.count);
    pending_repeat = pending_count();
    if (repeat_count == 2 && pending_repeat == 1 &&
        pending->sym.hash.type == HTT_IMPORT_SYS_SYM &&
        HashSingleTableFind("LateImportTarget", task.hash_table,
                            HTT_IMPORT_SYS_SYM) == &pending->sym.hash)
      checks |= 8;
    if (!Load(dv, "/LateImportProvider.BIN", task, LDF_SILENT) ||
        !image(provider, "/LateImportProvider"))
      return;
    auto *target = reinterpret_cast<CHashExport *>(HashSingleTableFind(
        "LateImportTarget", task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!target || !inside(provider, target->val, 1))
      return;
    checks |= 16;
    resolved_count = value(first.count);
    pending_resolved = pending_count();
    if (pending_resolved || pending->sym.hash.type != HTT_INVALID)
      return;
    if (resolved_count == 2)
      checks |= 32;
    if (!resolved(first, site, target->val))
      return;
    checks |= 64;
    if (CallHolyC0Checked(reinterpret_cast<const uint8_t *>(first.call),
                          &result) &&
        result == 42 && value(first.count) == 2)
      checks |= 128;
    if (!LoadPass2(*initial))
      return;
    again_count = value(first.count);
    if (again_count == 3)
      checks |= 256;
    auto *fresh =
        Load(dv, "/LateImportConsumer.BIN", task, LDF_SILENT | LDF_JUST_LOAD);
    if (!fresh || !image(second, "/LateImportConsumer") || !exports(second))
      return;
    if (second.header != first.header)
      checks |= 512;
    just_count = value(second.count);
    if (pending_count())
      return;
    if (!just_count)
      checks |= 1024;
    if (!LoadPass2(*fresh))
      return;
    pass1 = value(second.count);
    if (pass1 == 1)
      checks |= 2048;
    if (!LoadPass2(*fresh))
      return;
    pass2 = value(second.count);
    if (pass2 == 2)
      checks |= 4096;
    uint64_t fresh_result = 0;
    if (resolved(second, second.base + offset, target->val) &&
        value(first.count) == 3 &&
        CallHolyC0Checked(reinterpret_cast<const uint8_t *>(second.call),
                          &fresh_result) &&
        fresh_result == 42)
      checks |= 8192;
    if (first.count != second.count && first.call != second.call &&
        first.count - first.base == second.count - second.base &&
        first.call - first.base == second.call - second.base)
      checks |= 16384;
    if (!(first.base & 15) && !(provider.base & 15) && !(second.base & 15) &&
        (first.image_end <= provider.header ||
         provider.image_end <= first.header) &&
        (first.image_end <= second.header ||
         second.image_end <= first.header) &&
        (provider.image_end <= second.header ||
         second.image_end <= provider.header))
      checks |= 32768;
  };
  run();
  uint64_t args[]{default_count,  pending_default, repeat_count,
                  pending_repeat, resolved_count,  pending_resolved,
                  result,         again_count,     just_count,
                  pass1,          pass2,           checks};
  char text[512];
  SerialPutS(StrPrintJoin(
      text,
      "LI default %d %d\r\nLI repeat %d %d\r\nLI resolved %d %d\r\n"
      "LI call %d\r\nLI again %d\r\nLI just %d\r\nLI passes %d %d\r\n"
      "LI checks %X\r\nLI DONE\r\n",
      12, args));
}

void BootHostModuleReport(const CDrv &dv, CTask &task)
{
  CRedSeaDirEntry file;
  if (!RedSeaFileFind(dv, dv.root_clus, "HostModuleProbe.BIN", file, FUF_JUST_FILES))
    return;
  struct CSample
  {
    uintptr_t header, base, end, image_end, result, anchor;
    uint64_t value, values[5], checks;
  } samples[2]{};
  auto take = [&](CSample &s) {
    if (!Load(dv, "/HostModuleProbe.BIN", task, LDF_SILENT))
      return;
    // The native loader returns an opaque module; its hash record names the BIN
    // header.
    auto *module = reinterpret_cast<CHashGeneric *>(
        HashFind("/HostModuleProbe", task.hash_table, HTT_MODULE));
    auto *result = reinterpret_cast<CHashExport *>(
        HashFind("HostModuleResult", task.hash_table, HTT_EXPORT_SYS_SYM));
    auto *anchor = reinterpret_cast<CHashExport *>(
        HashFind("HostModuleAnchor", task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!module || !result || !anchor)
      return;
    s.header = module->user_data0;
    CBinFile header;
    MemCpy(&header, reinterpret_cast<const void *>(s.header), sizeof(header));
    if (header.bin_signature != BIN_SIGNATURE_VAL ||
        header.org != INVALID_PTR || header.file_size != file.size ||
        header.patch_table_offset < sizeof(header) ||
        header.patch_table_offset >= header.file_size)
      return;
    s.base = s.header + sizeof(header);
    s.end = s.header + header.patch_table_offset;
    s.image_end = s.header + header.file_size;
    s.result = result->val;
    s.anchor = anchor->val;
    s.checks = 32;
    auto inside = [&](uintptr_t address, size_t size) {
      return address >= s.base && address <= s.end && size <= s.end - address;
    };
    if (!inside(s.result, sizeof(s.value)) ||
        !inside(s.anchor, sizeof(s.values)))
      return;
    MemCpy(&s.value, reinterpret_cast<const void *>(s.result), sizeof(s.value));
    MemCpy(s.values, reinterpret_cast<const void *>(s.anchor),
           sizeof(s.values));
    if (s.values[0] == s.anchor)
      s.checks |= 1;
    if (inside(s.values[1], 32) && inside(s.values[2], 8) &&
        inside(s.values[3], 1))
      s.checks |= 2;
    if (s.values[2] == s.values[1] + 16)
      s.checks |= 4;
    if (s.values[4] == reinterpret_cast<uintptr_t>(char_bmp_alpha))
      s.checks |= 8;
    if (!(s.base & 63) && !(s.values[1] & 63))
      s.checks |= 16;
  };
  take(samples[0]);
  take(samples[1]);
  const auto &first = samples[0], &second = samples[1];
  uint64_t pair = 0;
  if ((first.checks & 1) && (second.checks & 1)) {
    if (first.image_end <= second.header || second.image_end <= first.header)
      pair |= 1;
    bool distinct = first.result != second.result;
    bool offsets = first.result - first.base == second.result - second.base;
    bool retained =
        *reinterpret_cast<volatile uint64_t *>(first.result) == first.value;
    for (unsigned i = 0; i < 5; i++) {
      if (i < 4) {
        distinct = distinct && first.values[i] != second.values[i];
        offsets = offsets && first.values[i] - first.base ==
                                 second.values[i] - second.base;
      }
      retained = retained && reinterpret_cast<volatile uint64_t *>(
                                 first.anchor)[i] == first.values[i];
    }
    if (distinct)
      pair |= 2;
    if (offsets)
      pair |= 4;
    if (first.values[4] == second.values[4])
      pair |= 8;
    if (retained)
      pair |= 16;
  }
  uint64_t args[]{first.value, second.value, first.checks, second.checks, pair};
  char text[192];
  SerialPutS(StrPrintJoin(text,
                          "HM results %016X %016X\r\nHM local %016X "
                          "%016X\r\nHM pair %016X\r\nHM DONE\r\n",
                          5, args));
}

void BootNativeImportReport(const CDrv &dv, CTask &task)
{
  CRedSeaDirEntry file;
  if (!RedSeaFileFind(dv, dv.root_clus, "NativeImportProbe.BIN", file, FUF_JUST_FILES))
    return;
  const auto call_abi = BootFileProgramReport(dv, "/CallABIProbe.HC");
  if (call_abi.okay && call_abi.value == 0x7F)
    SerialPutS("UnholyOS: call ABI checks passed\r\n");
  const auto port_hash_abi = BootFileProgramReport(dv, "/PortHashABIProbe.HC");
  if (port_hash_abi.okay && port_hash_abi.value == 0xFF)
    SerialPutS("UnholyOS: port and hash ABI checks passed\r\n");
  BootFileProgramReport(dv, "/KernelFieldProbe.HC");
  BootFileProgramReport(dv, "/BitTableProbe.HC");
  BootFileProgramReport(dv, "/HashListProbe.HC");
  BootFileProgramReport(dv, "/HashSizeProbe.HC");
  BootFileProgramReport(dv, "/HashLogicalProbe.HC");
  BootFileProgramReport(dv, "/MemoryLabelProbe.HC");
  BootFileProgramReport(dv, "/APEntryProbe.HC");
  auto address = [&](const char *name) {
    return HashFunAddr(HashFind(name,task.hash_table,HTT_FUN|HTT_EXPORT_SYS_SYM));
  };
  const auto public_put = address("PutS");
  const auto native_put = address("__unholyos_sysv.PutS");
  const auto native_cmp = address("__unholyos_sysv.StrCmpCpp");
  uint64_t value = 0, checks = 0;
  SerialPutS("NI START\r\n");
  if (Load(dv, "/NativeImportProbe.BIN", task, LDF_SILENT)) {
    const auto result = address("NativeImportResult");
    const auto pointers = address("NativeImportBindings");
    if (result && pointers) {
      uint64_t bindings[3];
      MemCpy(&value, reinterpret_cast<const void *>(result), sizeof(value));
      MemCpy(bindings, reinterpret_cast<const void *>(pointers),
             sizeof(bindings));
      if (native_put == reinterpret_cast<uintptr_t>(PutS) &&
          bindings[0] == native_put && native_put != public_put)
        checks |= 1;
      if (native_cmp == reinterpret_cast<uintptr_t>(StrCmpCpp) &&
          bindings[1] == native_cmp)
        checks |= 2;
      if (public_put && bindings[2] == public_put &&
          address("PutS") == public_put)
        checks |= 4;
    }
  }
  uint64_t args[]{value, checks};
  char text[96];
  SerialPutS(StrPrintJoin(
      text, "NI result %016X\r\nNI bindings %016X\r\nNI DONE\r\n", 2, args));
}
