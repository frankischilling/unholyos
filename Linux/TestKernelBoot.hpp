#pragma once

#include "../Kernel/KExts.UHPP"
#include "../Kernel/KMisc.UHPP"

// Advance one tick per MMIO transaction, including the high-word reads.
static constexpr uint64_t TestHPETRead(uint64_t start)
{
  struct CCounter {
    uint64_t ticks;
    constexpr uint32_t operator[](unsigned word)
    {
      return ticks++ >> (32*word);
    }
  } counter{start};
  return HPETRead(counter);
}

static_assert(TestHPETRead(0x2FFFFFFFD)==0x2FFFFFFFE);
static_assert(TestHPETRead(0x2FFFFFFFE)==0x300000001);
static_assert(TestHPETRead(0x2FFFFFFFF)==0x300000002);
static_assert(TestHPETRead(UINT64_MAX)==2);

static uint64_t VerifyNativeBootStorage(const std::string &output)
{
  const std::regex storage(
      R"(native BSS start (0x[0-9a-f]+), end (0x[0-9a-f]+), PML2 (0x[0-9a-f]+), checks (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output,match,storage),"Missing native boot storage report");
  const auto begin=std::stoull(match[1].str(),nullptr,16);
  const auto end=std::stoull(match[2].str(),nullptr,16);
  const auto pml2=std::stoull(match[3].str(),nullptr,16);
  const auto checks=std::stoull(match[4].str(),nullptr,16);
  Check(begin==0x102000 && begin<end && end<0x1000000 &&
            pml2==CeilDiv(end,4096)*4096 && checks==1,
        "Native BSS clear, pointer bounds or initial page placement failed");
  return pml2;
}

static uint64_t BootCPU(CMonitor &vm)
{
  constexpr auto adam = SYS_FIXED_AREA + offsetof(CSysFixedArea, adam);
  return ReadPhysical<1>(vm, adam + offsetof(CTask, gs))[0];
}

static uint64_t VerifyHandoff(CMonitor &vm, const std::string &output,
                              const CBootMedia &media,
                              const std::string &registers, bool desktop,
                              uint64_t pml2)
{
  const std::regex handoff(
      R"(DVD LBA (0x[0-9a-f]+), source (0x[0-9a-f]+), shift (0x[0-9a-f]+), )"
      R"(E820 entries (0x[0-9a-f]+), physical space (0x[0-9a-f]+), mapped space (0x[0-9a-f]+), )"
      R"(PML4 (0x[0-9a-f]+), heap base (0x[0-9a-f]+), run level (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, handoff), "Missing BIOS DVD handoff");
  Check(output.find("UnholyOS: PS/2 heap FIFOs 0x0000000000000001\r\n") !=
            std::string::npos,
        "PS/2 FIFO buffers are not allocated in the task heap");
  Check(output.find("UnholyOS: PS/2 installer queued 0x0000000000000001\r\n") !=
            std::string::npos,
        "Expected Adam's mouse installer task with the HolyC Exit address and a null argument");
  std::array<uint64_t, 9> fields;
  for (size_t i = 0; i < fields.size(); i++)
    fields[i] = std::stoull(match[i + 1].str(), nullptr, 16);
  auto [lba, source, shift, entries, physical, mapped, pml4, heap, level] =
      fields;
  Check(lba == media.lba && shift == media.shift && source == 4 &&
            entries > 0 && entries < 48 && level == 0xFFF,
        "Incorrect BIOS DVD handoff");
  Check(mapped == physical + (1ULL << 32) && physical >= (1ULL << 29),
        "Incorrect identity mapped address space");
  uint64_t dirs = CeilDiv(mapped, 1ULL << 30);
  Check(pml4 == pml2 + (dirs + CeilDiv(dirs, 512)) * 4096 &&
            heap == pml4 + 4096,
        "Incorrect initial page table layout");
  Check(registers.find("CS64") != std::string::npos &&
            std::regex_search(registers, match,
                              std::regex(R"(CR3=([0-9a-f]+))")) &&
            std::stoull(match[1].str(), nullptr, 16) == pml4,
        "QEMU registers disagree with kernel long mode handoff");
  const auto cpu = BootCPU(vm);
  Check(cpu >= heap && cpu <= UINT32_MAX - MP_PROCESSORS_NUM * sizeof(CCPU) &&
            std::regex_search(registers, match, std::regex(R"(GS =0060 ([0-9a-f]+))")) &&
            std::stoull(match[1].str(), nullptr, 16) == cpu,
        "GS and Adam must point to the live code-heap CPU table");
  const auto boot_cpu_idle_task = cpu + offsetof(CCPU, idle_task);
  const auto expected_task =
      desktop ? ReadPhysical<1>(vm, boot_cpu_idle_task)[0] : 0x100300;
  Check(expected_task && std::regex_search(registers, match,
                                          std::regex(R"(FS =0060 ([0-9a-f]+))")) &&
            std::stoull(match[1].str(), nullptr, 16) == expected_task,
        desktop ? "Idle FS does not point to the bootstrap CPU's idle task"
                : "FS does not point to Adam before server startup");
  return heap;
}

// Compiler/CExts.HC imports used by the native module. DocWrite has
// separate C++ and HolyC call sites.
static constexpr std::string_view compiler_doc_imports[]{
    "__unholyos_sysv.Doc2PlainTextCpp","__unholyos_sysv.DocBinsValidateCpp",
    "__unholyos_sysv.DocDelCpp","__unholyos_sysv.DocLoadCpp",
    "__unholyos_sysv.DocNewCpp","__unholyos_sysv.DocPrintCpp",
    "__unholyos_sysv.DocPutLineCpp","__unholyos_sysv.DocSizeCpp",
    "__unholyos_sysv.DocWriteCpp","__unholyos_sysv.DocWriteChecked","DocWrite"};

static bool CompilerDocImport(std::string_view name)
{
  return std::ranges::find(compiler_doc_imports,name)!=std::end(compiler_doc_imports);
}

struct CBootSymbols
{
  std::map<std::string, uint64_t> exports, modules;
  std::map<std::string, size_t> export_counts, module_counts;
  std::map<std::string, std::vector<uint64_t>> imports,resolved;
};

static std::string ReadGuestName(CMonitor &vm, uint64_t address, size_t limit = 256)
{
  Check(address >= 16, "Missing boot symbol name");
  std::string name;
  for (size_t offset = 0; offset < limit; offset += 64) {
    const auto words = ReadPhysical<8>(vm, address + offset);
    for (auto word : words)
      for (unsigned i = 0; i < 8; ++i, word >>= 8) {
        if (!(word & 255))
          return name;
        name.push_back(char(word));
      }
  }
  throw std::runtime_error("Unterminated boot symbol name");
}

static CBootSymbols ReadBootSymbols(CMonitor &vm)
{
  CBootSymbols symbols;
  std::set<uint64_t> seen, tables;
  auto table = ReadPhysical<1>(vm, 0x100300 + 0x3D0)[0];
  Check(table, "Missing boot hash table");
  while (table) {
    Check(table >= 16 && tables.size() < 16 && tables.insert(table).second,
          "Invalid or cyclic boot hash table chain");
    const auto header = ReadPhysical<4>(vm, table);
    Check(header[1] == 1023 && !header[2] && header[3],
          "Invalid boot hash table during compiler validation");
    for (size_t i = 0; i < 1024; i += 64) {
      const auto buckets = ReadPhysical<64>(vm, header[3] + i * 8);
      for (auto address : buckets)
        while (address) {
          Check(seen.size() < 16384, "Boot symbol tables exceed 16384 entries");
          Check(address >= 16 && seen.insert(address).second,
                "Invalid or repeated compiler symbol address");
          const auto entry = ReadPhysical<3>(vm, address);
          const auto type = uint32_t(entry[2]) & 0x1FFFF;
          if ((!type && entry[1]) || type == 1 || type == 2 || type == 0x4000) {
            const auto name = ReadGuestName(vm, entry[1]);
            if (type == 1) {
              symbols.exports.emplace(name, ReadPhysical<1>(vm, address + 64)[0]);
              ++symbols.export_counts[name];
            } else if (type == 0x4000) {
              symbols.modules.emplace(name, ReadPhysical<1>(vm, address + 24)[0]);
              ++symbols.module_counts[name];
            } else if (type==2)
              symbols.imports[name].push_back(address);
            else if (CompilerDocImport(name))
              symbols.resolved[name].push_back(address);
          }
          address = entry[0];
        }
    }
    table = header[0];
  }
  std::cout << "Checked " << seen.size() << " boot symbols across "
            << tables.size() << " hash tables\n";
  return symbols;
}

// Match SYS_HASH_STR in Kernel/KHashA.HC without modifying the guest's
// use counts. A desktop test needs only the bucket containing its export.
static constexpr uint64_t BootSymbolHash(std::string_view name)
{
  uint64_t hash=0;
  for (unsigned char ch:name)
    hash=std::rotl(hash,1)+ch;
  return hash+(hash>>16)+((hash>>15)&1);
}

static_assert(BootSymbolHash("TempleOS")==0x5DC5);

static uint64_t ReadBootExport(CMonitor &vm,std::string_view name)
{
  std::set<uint64_t> seen,tables;
  auto table=ReadPhysical<1>(vm,0x100300+0x3D0)[0];
  Check(table,"Missing boot hash table");
  while (table) {
    Check(table>=16 && tables.size()<16 && tables.insert(table).second,
          "Invalid or cyclic boot hash table chain");
    const auto header=ReadPhysical<4>(vm,table);
    Check(header[1]==1023 && !header[2] && header[3],
          "Invalid boot hash table during export lookup");
    auto address=ReadPhysical<1>(vm,header[3]+(BootSymbolHash(name)&header[1])*8)[0];
    while (address) {
      Check(address>=16 && seen.size()<8192 && seen.insert(address).second,
            "Invalid compiler symbol chain");
      const auto entry=ReadPhysical<3>(vm,address);
      if ((uint32_t(entry[2])&HTG_TYPE_MASK)==HTT_EXPORT_SYS_SYM &&
          ReadGuestName(vm,entry[1])==name)
        return ReadPhysical<1>(vm,address+offsetof(CHashExport,val))[0];
      address=entry[0];
    }
    table=header[0];
  }
  throw std::runtime_error("Missing boot export "+std::string(name));
}

static Bytes CaptureCompilerMemory(CMonitor &vm, const fs::path &path,
                                    uint64_t address, size_t bytes)
{
  Check(bytes && bytes < 16 * 1024 * 1024 && address &&
            address <= UINT64_MAX - bytes,
        "Invalid compiler capture extent");
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
             std::to_string(address) + R"(,"size":)" + std::to_string(bytes) +
             R"(,"filename":")" + path.string() + R"("}})");
  auto result = FileRead(path);
  Check(result.size() == bytes, "Incomplete compiler memory capture");
  return result;
}

static uint64_t BootAllocationSize(uint64_t bytes)
{
  Check(bytes <= 0x8000000, "Boot allocation is too large");
  bytes = (bytes + 23) & ~uint64_t{7};
  if (bytes < 1024)
    return bytes;
  uint64_t pages = CeilDiv(bytes + 24, 512);
  // MemPagTake's second page hash uses a power-of-two bucket plus
  // MEM_EXTRA_HASH2_PAGS, which is two pages.
  if (pages >= 256)
    pages = (uint64_t{1} << std::bit_width(pages - 2)) + 2;
  return pages * 512 - 24;
}

static uint64_t CompilerAllocationSize(uint64_t bytes)
{
  Check(bytes < 16 * 1024 * 1024, "Compiler allocation is too large");
  return BootAllocationSize(bytes);
}

static uint64_t VerifyCompilerAllocation(CMonitor &vm, uint64_t pointer,
                                         uint64_t owner, uint64_t bytes,
                                         bool aligned = false)
{
  Check(pointer >= 16, "Missing compiler allocation");
  auto allocation = pointer;
  if (aligned) {
    const auto displacement = int64_t(ReadPhysical<1>(vm, pointer - 8)[0]);
    Check(displacement < 0 && (0 - uint64_t(displacement)) <= pointer - 16,
          "Invalid aligned compiler allocation header");
    allocation += displacement;
  }
  const auto header = ReadPhysical<2>(vm, allocation - 16);
  const auto expected = CompilerAllocationSize(bytes);
  if (header != std::array<uint64_t, 2>{owner, expected}) {
    std::ostringstream message;
    message << "Compiler allocation at 0x" << std::hex << pointer
            << " owner 0x" << header[0] << ", expected 0x" << owner
            << std::dec << ", size " << header[1] << ", expected " << expected;
    throw std::runtime_error(message.str());
  }
  return header[1];
}

struct CCompilerState
{
  uint64_t code_used = 0, data_used = 0;
  uint64_t payload_begin = 0, payload_end = 0;
  uint64_t gr_blot_export = 0, dc_diff_export = 0;
  bool init_started = false, initialized = false;
  std::string unresolved;
};

static void VerifyCompilerTables(CMonitor &vm, CCompilerState &state,
                                 const CBootSymbols &symbols, uint64_t owner)
{
  const auto addr = symbols.exports.at("cmp"),
             uasm = symbols.exports.at("uasm");
  Check(addr >= state.payload_begin && addr + 536 <= state.payload_end &&
            uasm >= state.payload_begin && uasm + 56 <= state.payload_end,
        "Compiler tables fall outside the loaded module");
  const auto c = ReadPhysical<67>(vm, addr);
  const auto u = ReadPhysical<7>(vm, uasm);
  if (state.init_started) {
    Check(c[17] == addr + 136 && c[18] == addr + 136 && c[19] == 1 && !c[23],
          "Invalid initial compiler NOP queue");
    for (unsigned i = 46; i <= 49; i++)
      state.data_used += VerifyCompilerAllocation(vm, c[i], owner, 0x127 * 4);
    Check(c[50] == 6 && c[51] == 2 && c[53] == 0xCCC0 && c[54] == 0x3000,
          "Compiler register counts or masks differ");
    for (unsigned i = 55; i <= 56; i++)
      state.data_used += VerifyCompilerAllocation(vm, c[i], owner, 16);
    Check(ReadPhysical<2>(vm, c[55]) ==
                  std::array<uint64_t, 2>{0x0F0E0B0A0706, 0} &&
              ReadPhysical<2>(vm, c[56]) == std::array<uint64_t, 2>{0x0D0C, 0},
          "Compiler register order differs");
  }
  if (!state.initialized) {
    Check(std::all_of(c.begin(), c.begin() + 17, [](auto x) { return !x; }) &&
              u == std::array<uint64_t, 7>{},
          "Failed compiler published assembler tables");
    return;
  }
  Check(c[0] && ReadPhysical<4>(vm, c[0])[1] == 1023 && u[2] == 924 &&
            u[3] == 909 && u[4] == 0xC00880888880 && u[5] == 0xFE &&
            u[6] == 0xF00000,
        "Invalid assembler or disassembler tables");
  state.data_used += VerifyCompilerAllocation(vm, u[0], owner, 924 * 8);
  state.data_used += VerifyCompilerAllocation(vm, u[1], owner, 909 * 8);
  for (const auto &type : compiler_internal_types) {
    state.code_used += CompilerAllocationSize(5 * 128);
    state.data_used +=
        CompilerAllocationSize(std::string_view(type.name).size() + 1);
  }
}

static size_t VerifyCompilerDocs(CMonitor &vm,const CBootSymbols &symbols,
                                 const std::vector<CCompilerRecord> &records,
                                 uint64_t image,const Bytes &prepared,const Bytes &actual,
                                 CBootPhase phase)
{
  const bool initialized=CompilerInitialized(phase);
  const auto &expected=initialized ? symbols.resolved : symbols.imports;
  const auto &other=initialized ? symbols.imports : symbols.resolved;
  const auto base=image+32;
  std::set<std::string> names;
  std::string name;
  size_t sites=0;
  for (const auto &r:records) {
    if (r.type!=8 && r.type!=11)
      continue;
    if (!r.name.empty())
      name=r.name;
    if (!CompilerDocImport(name))
      continue;
    if (!r.name.empty()) {
      auto found=expected.find(name);
      Check(names.insert(name).second && found!=expected.end() &&
                found->second.size()==1 && !other.contains(name),
            "Missing, repeated or mistimed DolDoc import");
      const auto entry=ReadPhysical<sizeof(CHashImport)/8>(vm,found->second.front());
      Check(uint32_t(entry[2])==(initialized ? 0u : 2u) &&
                entry[8]==base && entry[9]==image+r.offset,
            "Incorrect DolDoc import cursor");
      Check(symbols.exports.contains(name)==initialized &&
                (!initialized || symbols.export_counts.at(name)==1),
            "Incorrect DolDoc export lifetime");
    }
    size_t width=r.type==8 ? 4 : 8;
    uint64_t value=ReadLE(prepared,32+r.value,width);
    if (initialized) {
      value=symbols.exports.at(name);
      if (r.type==8)
        value=uint32_t(value-(base+r.value)-4);
    }
    Check(ReadLE(actual,32+r.value,width)==value,"Incorrect DolDoc relocation");
    ++sites;
  }
  for (auto expected_name:compiler_doc_imports) {
    bool missing=phase==CBootPhase::CompilerUnknownDocImport &&
                 expected_name=="__unholyos_sysv.DocNewCpp";
    Check(names.contains(std::string(expected_name))!=missing,"Incorrect set of compiler DolDoc imports");
  }
  std::cout<<"Verified "<<names.size()<<" DolDoc imports and "<<sites
           <<(initialized ? " resolved sites\n" : " pending sites\n");
  return initialized ? 0 : names.size();
}

static CCompilerState VerifyCompiler(CMonitor &vm, const fs::path &dir,
                                      const std::string &output,
                                      const CBootMedia &media, CBootPhase phase,
                                      const CBootSymbols &symbols, uint64_t pml2)
{
  const auto semas=symbols.exports.at("sys_semas");
  constexpr auto sema_bytes=SEMA_SEMAS_NUM*sizeof(CSema);
  Check(semas>=0x102000 && semas<=pml2-sema_bytes && semas%sizeof(CSema)==0 &&
            symbols.exports.at("SYS_SEMAS")==semas,
        "The semaphore aliases do not point to the aligned kernel array");
  const auto ext_addr=ReadPhysical<1>(vm,symbols.exports.at("SYS_EXTERN_TABLE"))[0];
  std::array<uint64_t,5> expected_ext{};
  if (phase==CBootPhase::Desktop) {
    Check(ReadBootExport(vm,"gr")==symbols.exports.at("gr") &&
          ReadBootExport(vm,"SYS_RUN_LEVEL")==symbols.exports.at("SYS_RUN_LEVEL"),
          "Boot export bucket lookup differs from the full symbol census");
    expected_ext[0]=symbols.exports.at("WinToTop");
    expected_ext[1]=symbols.exports.at("WinFocus");
  }
  Check(ext_addr && ReadPhysical<5>(vm,ext_addr)==expected_ext,
        "Wrong system extension table for the boot phase");
  const auto define_native =
      symbols.exports.find("__unholyos_sysv.DefineLstLoadCpp");
  const auto define_public = symbols.exports.find("DefineLstLoad");
  const auto kernel = symbols.modules.find("/Kernel/Kernel");
  Check(
      kernel != symbols.modules.end() &&
          define_native != symbols.exports.end() &&
          define_public != symbols.exports.end() &&
          symbols.export_counts.at("__unholyos_sysv.DefineLstLoadCpp") == 1 &&
          symbols.export_counts.at("DefineLstLoad") == 1 &&
          define_native->second != define_public->second &&
          define_native->second >= kernel->second + 32 &&
          define_native->second < kernel->second + media.kernel_size &&
          define_public->second >= kernel->second + 32 &&
          define_public->second < kernel->second + media.kernel_size,
      "Compiler definition import does not use a distinct native kernel entry");
  const auto level = symbols.exports.find("SYS_RUN_LEVEL");
  Check(level != symbols.exports.end(), "Missing live compiler run level");
  auto run_level = ReadPhysical<1>(vm, level->second, 'w')[0];
  if (phase == CBootPhase::Desktop)
    run_level &= ~(RLF_ONCE_ADAM | RLF_ONCE_USER); // The first terminal runs Once asynchronously.
  Check(run_level ==
            (phase == CBootPhase::Desktop ? 0x7FFFFu
             : CompilerInitialized(phase) ? 0x1FFFu : 0xFFFu),
        "Unexpected run level for the boot phase");
  const auto debug=ReadPhysical<1>(vm,semas+SEMA_DBG_MODE*sizeof(CSema))[0]&1;
  Check(bool(debug)==!CompilerInitialized(phase),
        "Debug mode must end when compiler initialization succeeds");
  const auto capture=symbols.exports.at("scrncast");
  Check(ReadPhysical<1>(vm,capture+offsetof(CScrnCastGlbls,t0_now))[0]!=0,
        "Missing initial screen capture date");
  std::smatch match;
  Check(std::regex_search(output, match,
                         std::regex(R"(compiler imports (0x[0-9a-f]+))")),
        "Missing compiler import publication slot");
  const auto publication = std::stoull(match[1].str(), nullptr, 16);
  const auto bindings = ReadPhysical<1>(vm, publication)[0];
  Check(bool(bindings) == CompilerBound(phase),
        "Compiler imports were partially or prematurely published");
  const std::regex report(
      R"(compiler module (0x[0-9a-f]+), image (0x[0-9a-f]+), size (0x[0-9a-f]+), )"
      R"(patch table (0x[0-9a-f]+), loaded hash (0x[0-9a-f]+))");
  const bool reported = std::regex_search(output, match, report);
  auto module_entry = symbols.modules.find("/Compiler/Compiler");
  if (!CompilerLoaded(phase)) {
    Check(!reported && module_entry == symbols.modules.end() &&
              !symbols.exports.contains(std::string(compiler_status_name)) &&
              !symbols.exports.contains(std::string(compiler_types_name)) &&
              !symbols.exports.contains(std::string(compiler_code_tools_name)) &&
              !symbols.exports.contains(std::string(compiler_sprite_resource_name)) &&
              !symbols.exports.contains(std::string(compiler_adam_startup_name)) &&
              !symbols.exports.contains(std::string(compiler_home_startup_name)),
          "Rejected compiler module published executable state");
    for (auto name : compiler_native_names)
      Check(!symbols.exports.contains("__unholyos_sysv." + std::string(name)),
            "Rejected compiler has a native export");
    for (auto name : compiler_public_names)
      Check(!symbols.exports.contains(std::string(name)),
            "Rejected compiler has a public HolyC export");
    return {};
  }
  Check(reported && module_entry != symbols.modules.end(),
        "Missing loaded compiler module report or hash entry");
  std::array<uint64_t, 5> fields;
  for (size_t i = 0; i < fields.size(); ++i)
    fields[i] = std::stoull(match[i + 1].str(), nullptr, 16);
  const auto [module, image, size, patch, loaded_hash] = fields;
  const auto records = CompilerRecords(media.compiler);
  const auto types_offset = CompilerInternalTypesOffset(media.compiler, records);
  const auto base = image + 32;
  const auto alignment = uint64_t{1} << media.compiler[2];
  Check(image > 0x100000 && image < 0x80000000 && size == media.compiler.size() &&
            size <= 0x80000000 - image && patch == ReadLE(media.compiler, 16, 8) &&
            !(base & (alignment - 1)) && module_entry->second == image &&
            symbols.module_counts.at("/Compiler/Compiler") == 1,
        "Loaded compiler range, alignment, or module hash entry differs");
  auto prepared = media.compiler;
  std::string import_name, unresolved;
  unsigned main_count = 0;
  for (const auto &record : records) {
    if (record.type == 16 || record.type == 17) {
      const auto value = record.type == 16 ? base + record.value : record.value;
      const auto found = symbols.exports.find(record.name);
      Check(found != symbols.exports.end() && found->second == value &&
                symbols.export_counts.at(record.name) == 1,
            "Compiler export did not relocate into the loaded module");
    } else if (record.type == 8 || record.type == 11) {
      if (!record.name.empty())
        import_name = record.name;
      // The loader reports this hash before CInit. DolDoc supplies
      // these targets later when Adam starts.
      if (CompilerDocImport(import_name))
        continue;
      const auto found = symbols.exports.find(import_name);
      if (found == symbols.exports.end()) {
        Check((phase==CBootPhase::CompilerUnresolvedImport ||
               (phase==CBootPhase::CompilerUnknownDocImport &&
                import_name=="__unholyos_sysv.DocNowCpp")) &&
                  (unresolved.empty() || unresolved == import_name),
              "Unexpected unresolved compiler import");
        unresolved = import_name;
        continue;
      }
      const auto value = record.type == 8
                             ? found->second - (base + record.value) - 4
                             : found->second;
      WriteLE(prepared, 32 + record.value, value, record.type == 8 ? 4 : 8);
    } else if (record.type == 20) {
      for (auto offset : record.offsets) {
        const auto value = ReadLE(prepared, 32 + offset, 4) + base;
        Check(value < 0x80000000, "Compiler absolute relocation escaped code RAM");
        WriteLE(prepared, 32 + offset, value, 4);
      }
    } else if (record.type == 25)
      ++main_count;
  }
  Check(main_count == 1 &&
            (!unresolved.empty()) == (phase == CBootPhase::CompilerUnresolvedImport ||
                                      phase == CBootPhase::CompilerUnknownDocImport),
        "Compiler entry count or unresolved-import state differs");
  uint64_t hash = 14695981039346656037ULL;
  for (auto byte : prepared)
    hash = (hash ^ byte) * 1099511628211ULL;
  Check(hash == loaded_hash,
        "Loaded compiler bytes differ from the disk image and its relocations");
  const auto actual = CaptureCompilerMemory(vm, dir / "compiler-image.bin", image, size);
  const auto pending_docs=VerifyCompilerDocs(vm,symbols,records,image,prepared,actual,phase);
  Check(std::equal(prepared.begin(), prepared.begin() + 32, actual.begin()) &&
            std::equal(prepared.begin() + patch, prepared.end(), actual.begin() + patch),
        "Compiler initialization changed its header or patch table");
  const auto types = symbols.exports.find(std::string(compiler_types_name));
  Check(types != symbols.exports.end() &&
            symbols.export_counts.at(std::string(compiler_types_name)) == 1 &&
            types->second == image + types_offset &&
            std::equal(compiler_internal_type_bytes.begin(),
                       compiler_internal_type_bytes.end(),
                       actual.begin() + types_offset),
        "Live internal type table differs from its compiler payload storage");
  std::cout << "Verified compiler internal types "
            << std::size(compiler_internal_types) << ", bytes "
            << compiler_internal_type_bytes.size() << '\n';
  const auto state = ReadPhysical<5>(vm, module);
  Check(state[0] == image && state[1] && state[2] == records.size() &&
            state[3] == pending_docs+(unresolved.empty() ? 0u : 1u) &&
            (state[4] & 0xFFFF) == (CompilerBound(phase) ? 0x101u : 1u),
        "Compiler metadata or execution gate differs");
  const auto raw_records = CaptureCompilerMemory(
      vm, dir / "compiler-records.bin", state[1], records.size() * 64);
  for (size_t i = 0; i < records.size(); ++i) {
    const auto &record = records[i];
    const auto at = i * 64;
    Check(ReadLE(raw_records, at, 8) == image + record.offset &&
              ReadLE(raw_records, at + 8, 8) ==
                  (record.offsets_offset ? image + record.offsets_offset : 0) &&
              ReadLE(raw_records, at + 16, 8) == image + record.name_offset &&
              !ReadLE(raw_records, at + 24, 8) &&
              ReadLE(raw_records, at + 32, 4) == record.value &&
              ReadLE(raw_records, at + 36, 1) == record.type &&
              !ReadLE(raw_records, at + 40, 8) &&
              !ReadLE(raw_records, at + 48, 8) &&
              !ReadLE(raw_records, at + 56, 8),
          "Compiler load record differs from its disk patch record");
  }
  const auto status = symbols.exports.find(std::string(compiler_status_name));
  Check(status != symbols.exports.end() && !(status->second & 7) &&
            status->second >= base && status->second <= image + patch - 8 &&
            ReadLE(media.compiler, status->second - image, 8) == 0,
        "Compiler initialization status is outside zeroed module storage");
  const auto expected_status = CompilerInitialized(phase) ? uint64_t{1}
                               : CompilerBound(phase) ? UINT64_MAX : 0;
  Check(ReadPhysical<1>(vm, status->second)[0] == expected_status,
        "Compiler initialization status or rejected-entry execution differs");
  if (bindings) {
    const auto targets = ReadPhysical<std::size(compiler_native_names)>(vm, bindings);
    for (size_t i = 0; i < std::size(compiler_native_names); ++i) {
      const auto found = symbols.exports.find(
          "__unholyos_sysv." + std::string(compiler_native_names[i]));
      Check(found != symbols.exports.end() && targets[i] == found->second &&
                targets[i] >= base && targets[i] < image + patch,
            "A compiler reverse import points outside its loaded module");
    }
    const auto tail = ReadPhysical<3>(vm, bindings + targets.size() * 8);
    const auto globals = symbols.exports.find(std::string(compiler_glbls_name));
    const auto code_tools = symbols.exports.find(std::string(compiler_code_tools_name));
    const auto sprite_resource =
        symbols.exports.find(std::string(compiler_sprite_resource_name));
    const auto make_adam =
        symbols.exports.find(std::string(compiler_adam_startup_name));
    const auto adam_startup = ReadPhysical<1>(vm, bindings + 192)[0];
    const auto make_home =
        symbols.exports.find(std::string(compiler_home_startup_name));
    const auto home_startup = ReadPhysical<1>(vm, bindings + 232)[0];
    const auto controls=ReadPhysical<std::size(compiler_ctrl_names)>(vm,bindings+240);
    for (size_t i=0;i<std::size(compiler_ctrl_names);i++) {
      const auto found=symbols.exports.find(
          "__unholyos_sysv."+std::string(compiler_ctrl_names[i]));
      Check(found!=symbols.exports.end() && controls[i]==found->second &&
                controls[i]>=base && controls[i]<image+patch,
            "A compiler control reverse import points outside its loaded module");
    }
    Check(globals != symbols.exports.end() && tail[0] == globals->second &&
              tail[0] >= base && tail[0] < image + patch &&
              code_tools != symbols.exports.end() && tail[1] == code_tools->second &&
              tail[1] >= base && tail[1] < image + patch &&
              sprite_resource != symbols.exports.end() &&
              tail[2] == sprite_resource->second &&
              tail[2] >= base && tail[2] < image + patch &&
              make_adam != symbols.exports.end() && adam_startup == make_adam->second &&
              adam_startup >= base && adam_startup < image + patch &&
              make_home != symbols.exports.end() && home_startup == make_home->second &&
              home_startup >= base && home_startup < image + patch,
          "The compiler globals or startup reverse imports differ");
  }
  if (!unresolved.empty()) {
    const auto found = symbols.imports.find(unresolved);
    Check(found != symbols.imports.end() && found->second.size() == 1,
          "Missing unresolved compiler import record");
    const auto pending = ReadPhysical<sizeof(CHashImport) / 8>(vm, found->second[0]);
    const auto site = std::ranges::find_if(records, [&](const auto &record) {
      return (record.type == 8 || record.type == 11) && record.name == unresolved;
    });
    Check(site != records.end() && pending[8] == base && pending[9] == image + site->offset,
          "Unresolved compiler import belongs to the wrong module");
  }
  const auto owner = ReadPhysical<1>(vm, 0x100300 + 0x28)[0];
  CCompilerState result;
  result.gr_blot_export = symbols.exports.at("GrBlot");
  result.dc_diff_export = symbols.exports.at("DCDiff");
  result.data_used = VerifyCompilerAllocation(vm, module, owner, 40) +
                     VerifyCompilerAllocation(vm, state[1], owner, records.size() * 64);
  if (bindings)
    result.data_used +=
        VerifyCompilerAllocation(vm, bindings, owner, sizeof(CCompilerImports));
  const auto misalignment = (0 - uint64_t{32}) & (alignment - 1);
  result.code_used = VerifyCompilerAllocation(
      vm, image, 0x101188, size + alignment - 1 + 8 + misalignment, true);
  result.payload_begin = base;
  result.payload_end = image + patch;
  result.init_started = CompilerBound(phase);
  result.initialized = CompilerInitialized(phase);
  VerifyCompilerTables(vm,result,symbols,owner);
  result.unresolved = unresolved;
  std::cout << "Verified compiler module " << size << " bytes, " << records.size()
            << " patch records, imports " << (bindings ? 16 : 0)
            << ", status " << int64_t(expected_status) << '\n';
  return result;
}

static void VerifyUncachedAlias(CMonitor &vm, const std::string &output,
                                uint64_t pml2)
{
  constexpr uint64_t four_gib = 1ULL << 32, page = 1ULL << 21;
  const std::regex alias_report(
      R"(mapped space (0x[0-9a-f]+).*uncached alias (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, alias_report),
        "Missing uncached alias");
  uint64_t mapped = std::stoull(match[1].str(), nullptr, 16);
  uint64_t alias = std::stoull(match[2].str(), nullptr, 16);
  Check(alias == mapped - four_gib && alias >= four_gib && alias % page == 0,
        "Incorrect uncached alias base");

  constexpr uint64_t ad = 0x60; // Accessed and dirty bits set by the CPU.
  uint64_t entry = pml2 + (alias / page) * sizeof(uint64_t);
  Check((ReadPhysical<1>(vm, entry - sizeof(uint64_t))[0] & ~ad) ==
            ((alias - page) | 0x87),
        "Uncached alias overlaps the identity map");
  for (uint64_t i = 0; i < four_gib / page; i += 64) {
    auto rows = ReadPhysical<64>(vm, entry + i * sizeof(uint64_t));
    for (uint64_t j = 0; j < rows.size(); j++)
      Check((rows[j] & ~ad) == (((i + j) * page) | 0x197),
            "Incorrect uncached page mapping");
  }
}

struct CTestE820
{
  uint64_t base, size, type;
};

static std::vector<CTestE820> ReadE820(CMonitor &vm)
{
  std::vector<CTestE820> entries;
  for (uint64_t i = 0; i < 48; i++) {
    auto words = ReadPhysical<5>(vm, 0x7C44 + i * 20, 'w');
    uint64_t type = words[4] & 255;
    if (!type)
      break;
    entries.push_back(
        {words[0] | (words[1] << 32), words[2] | (words[3] << 32), type});
  }
  return entries;
}

static uint64_t VerifyDeviceRanges(CMonitor &vm, const std::string &output,
                                   const std::vector<CTestE820> &e820)
{
  struct Range
  {
    uint64_t base, end, type;
  };
  std::vector<Range> expected{{0xE0000000, 0xF0000000, 0}};
  for (auto [base, size, type] : e820) {
    auto free =
        std::find_if(expected.begin(), expected.end(), [&](Range range) {
          return !range.type && base >= range.base && base <= range.end &&
                 size <= range.end - base;
        });
    if (free == expected.end())
      continue;

    Range whole = *free;
    free = expected.erase(free);
    if (base != whole.base)
      free = expected.insert(free, {whole.base, base, 0}) + 1;
    free = expected.insert(free, {base, base + size, type}) + 1;
    if (base + size != whole.end)
      expected.insert(free, {base + size, whole.end, 0});
  }

  const std::regex line(R"(device ranges (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, line), "Missing device range list");
  uint64_t head = std::stoull(match[1].str(), nullptr, 16);
  auto links = ReadPhysical<2>(vm, head);
  uint64_t prev = head, next = links[0];
  for (auto range : expected) {
    Check(next && next != head, "Device range list ends early");
    auto node = ReadPhysical<5>(vm, next);
    Check(node[1] == prev && node[2] == range.type && node[3] == range.base &&
              node[4] == range.end - range.base,
          "Invalid 32-bit device range");
    prev = next;
    next = node[0];
  }
  Check(next == head && links[1] == prev, "Device range list does not close");
  return expected.size() * 0x38;
}

static void VerifyKernelGlobals(CMonitor &vm, const std::string &output)
{
  const std::regex globals(
      R"(device ranges (0x[0-9a-f]+), cache line (0x[0-9a-f]+), focus (0x[0-9a-f]+), macro queue (0x[0-9a-f]+), reverse bits (0x[0-9a-f]+), set bits (0x[0-9a-f]+), ext slots (0x[0-9a-f]+), pow10 (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, globals), "Missing kernel globals");
  std::array<uint64_t, 8> values;
  for (size_t i = 0; i < values.size(); i++)
    values[i] = std::stoull(match[i + 1].str(), nullptr, 16);
  auto [ranges, line, focus, macro, reverse, set, ext, pow] = values;
  Check(line == 64 && focus == 0x100300, "Wrong cache line or focus task");
  uint64_t pci = ranges + 0x28;
  Check(ReadPhysical<2>(vm, macro) == std::array<uint64_t, 2>{macro, macro} &&
            ReadPhysical<2>(vm, pci) == std::array<uint64_t, 2>{pci, pci},
        "Invalid macro or PCI queue");
  Check(ext!=0,"Missing system extension table");

  auto rev = ReadPhysical<32>(vm, reverse);
  auto counts = ReadPhysical<32>(vm, set);
  for (unsigned i = 0; i < 256; i++) {
    unsigned expected = 0;
    for (unsigned n = 0; n < 8; n++)
      expected = (expected << 1) | ((i >> n) & 1);
    unsigned shift = (i % 8) * 8;
    Check(((rev[i / 8] >> shift) & 255) == expected &&
              ((counts[i / 8] >> shift) & 255) ==
                  static_cast<unsigned>(std::popcount(i)),
          "Invalid bit table");
  }

  // FNV-1a over the pinned guest's 618 binary64 slots, in memory order.
  uint64_t hash = 14695981039346656037ULL;
  auto add = [&](const auto &rows) {
    for (uint64_t value : rows)
      for (unsigned i = 0; i < 8; i++) {
        hash = (hash ^ (value & 255)) * 1099511628211ULL;
        value >>= 8;
      }
  };
  for (unsigned i = 0; i < 576; i += 64)
    add(ReadPhysical<64>(vm, pow + i * 8));
  add(ReadPhysical<42>(vm, pow + 576 * 8));
  Check(hash == 0x751D732DD7097C40,
        "Decimal power table differs from TempleOS");
}

static void WaitForOnceStartup(CMonitor &vm)
{
  constexpr auto once = RLF_ONCE_ADAM | RLF_ONCE_USER;
  constexpr auto idle = TASKF_IDLE | TASKF_AWAITING_MSG;
  vm.ResetDeadline(15s);
  const auto level = ReadBootExport(vm,"SYS_RUN_LEVEL");
  const auto user = ReadPhysical<1>(vm,ReadBootExport(vm,"sys_focus_task"))[0];
  Check(user, "Missing focused terminal for Once startup");
  for (unsigned attempt = 0; attempt < 150; attempt++) {
    if ((ReadPhysical<1>(vm, level, 'w')[0] & once) == once &&
        (ReadPhysical<1>(vm, user + offsetof(CTask, task_flags), 'w')[0] & idle) == idle)
      return;
    std::this_thread::sleep_for(50ms);
  }
  throw std::runtime_error("First terminal did not finish Once startup");
}

static std::string StopAtIdle(CMonitor &vm,bool check_mouse=false)
{
  const auto attempts=check_mouse ? ReadBootExport(vm,"ms_hard")+
      offsetof(CMsHardStateGlbls,install_attempts) : 0;
  const auto head=check_mouse ? BootCPU(vm)+offsetof(CCPU,next_dying) : 0;
  auto delay=5ms;
  for (unsigned attempt=0;attempt<(check_mouse ? 150u : 30u);attempt++) {
    std::this_thread::sleep_for(delay);
    vm.Command(R"({"execute":"stop"})");
    auto registers=vm.Hmp("info registers");
    if (registers.find("HLT=1")!=std::string::npos) {
      // The installer increments its counter before Exit queues the dying task.
      // Read both while the guest is halted so the heap snapshot is consistent.
      if (!check_mouse || (ReadPhysical<1>(vm,attempts)[0] &&
                           ReadPhysical<1>(vm,head)[0]==head))
        return registers;
      delay=20ms;
    }
    vm.Command(R"({"execute":"cont"})");
  }
  throw std::runtime_error(check_mouse ? "Kernel did not idle after mouse task cleanup" :
                           "Kernel did not halt between timer interrupts");
}

static void VerifyInterrupts(CMonitor &vm, const std::string &output,
                             const std::string &registers, bool startup,
                             bool desktop)
{
  const std::regex report(R"(IDT (0x[0-9a-f]+))");
  const std::regex idtr(R"(IDT=\s*([0-9a-f]+)\s+([0-9a-f]+))");
  const std::regex flags(R"(RFL=([0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, report), "Missing interrupt table");
  uint64_t base = std::stoull(match[1].str(), nullptr, 16);
  Check(base && std::regex_search(registers, match, idtr) &&
            std::stoull(match[1].str(), nullptr, 16) == base &&
            std::stoull(match[2].str(), nullptr, 16) == 0xFFF,
        "Incorrect interrupt table register");
  Check(std::regex_search(registers, match, flags) &&
            (std::stoull(match[1].str(), nullptr, 16) & 0x200),
        "The idle kernel has maskable interrupts disabled");

  constexpr uint64_t attrs = 0x8E0000400000;
  constexpr uint64_t attrs_mask = 0xFFFFFFFF0000;
  std::array<uint64_t, 256> targets;
  for (unsigned i = 0; i < 256; i += 32) {
    auto gates = ReadPhysical<64>(vm, base + i * 16);
    for (unsigned j = 0; j < 32; j++) {
      uint64_t lo = gates[2 * j], hi = gates[2 * j + 1];
      Check((lo & attrs_mask) == attrs && !(hi >> 32),
            "Invalid ring-0 interrupt gate");
      targets[i + j] = (hi << 32) | ((lo >> 32) & 0xFFFF0000) | (lo & 0xFFFF);
      Check(targets[i + j] != 0, "Interrupt gate has a null target");
    }
  }

  uint64_t stubs = targets[1] - 7, fallback = targets[0x22];
  const std::array<uint64_t, 8> handlers{fallback, targets[0], targets[2],
                                         targets[0x20], targets[0x21], targets[0x2C],
                                         targets[0x30], targets[0x31]};
  auto distinct = handlers;
  std::sort(distinct.begin(), distinct.end());
  Check(std::adjacent_find(distinct.begin(), distinct.end()) == distinct.end(),
        "Dedicated interrupt gates share a handler");
  for (unsigned vector = 0; vector < 256; vector++) {
    bool uses_stub =
        (vector > 0 && vector < 0x20 && vector != 2) || vector == 0x32;
    bool dedicated = vector == 0 || vector == 2 || vector == 0x20 ||
                     vector == 0x21 || vector == 0x2C || vector == 0x30 ||
                     vector == 0x31 || vector == 0xFF;
    if (uses_stub)
      Check(targets[vector] == stubs + vector * 7, "Incorrect fault gate");
    else if (!dedicated)
      Check(targets[vector] == fallback, "Incorrect default interrupt gate");
  }
  uint64_t fault = 0;
  for (unsigned vector : {0U, 1U, 13U, 0x32U, 255U}) {
    uint64_t addr = stubs + vector * 7;
    uint64_t stub = ReadPhysical<1>(vm, addr)[0];
    Check((stub & 0xFFFFFF) == (0xE9006A | (vector << 8)),
          "Incorrect fault stub encoding");
    uint64_t target = addr + 7 + static_cast<int32_t>(stub >> 24);
    if (vector == 0)
      fault = target;
    Check(target && target == fault, "Incorrect fault stub destination");
  }

  auto pic = vm.Hmp("info pic");
  Check(std::regex_search(
            pic, std::regex(R"(pic0: [^\\]*imr=f8 [^\\]*irq_base=20)")) &&
            std::regex_search(
                pic, std::regex(R"(pic1: [^\\]*imr=ef [^\\]*irq_base=28)")),
        "PIC vector offsets or masks differ from boot configuration");
  const std::regex timer(R"(counters (0x[0-9a-f]+), timer read (0x[0-9a-f]+))");
  Check(std::regex_search(output, match, timer), "Missing PIT timer state");
  auto counters = ReadPhysical<2>(vm, std::stoull(match[1].str(), nullptr, 16));
  uint64_t timer_read = std::stoull(match[2].str(), nullptr, 16);
  uint64_t ticks = counters[0] - 1;
  const auto cpu0 = BootCPU(vm);
  auto idle_ticks = ReadPhysical<1>(vm, cpu0 + offsetof(CCPU, idle_pt_hits))[0];
  auto swaps = ReadPhysical<1>(vm, cpu0 + offsetof(CCPU, swap_cnter))[0];
  auto adam_swaps = ReadPhysical<1>(vm, 0x1004B8)[0];
  Check(counters[0] >= 3 && counters[1] == ticks * 1193 &&
            timer_read <= counters[1] + 1193 &&
            ReadPhysical<1>(vm, cpu0 + offsetof(CCPU, total_jiffies))[0] == ticks &&
            idle_ticks <= ticks &&
            swaps >= ticks - idle_ticks && adam_swaps <= swaps,
        "PIT timer and task restoration counters disagree");
  if (startup)
    Check(idle_ticks > 0, "The scheduler did not idle while tasks slept");
  else if (desktop)
    Check(adam_swaps>=3 && swaps>adam_swaps,
          "PIT did not restore Adam and the window manager");
  else
    Check(adam_swaps>=3 && swaps>adam_swaps &&
              (!idle_ticks || output.find(DVD_PORT_PROMPT)!=std::string::npos),
          "PIT did not restore Adam and the mouse installer");
}

static void VerifyClock(CMonitor &vm, const std::string &output,
                        uint32_t host_bridge, bool hpet_enabled,
                        bool compiler_ready)
{
  const std::regex report(
      R"(counters (0x[0-9a-f]+), timer read 0x[0-9a-f]+, )"
      R"(PCI directory (0x[0-9a-f]+), PCI service (0x[0-9a-f]+), )"
      R"(PCI host (0x[0-9a-f]+), HPET read (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, report),
        "Missing PCI and clock state");
  uint64_t counters = std::stoull(match[1].str(), nullptr, 16);
  uint64_t directory = std::stoull(match[2].str(), nullptr, 16);
  uint64_t service = std::stoull(match[3].str(), nullptr, 16);
  uint64_t pci_host = std::stoull(match[4].str(), nullptr, 16);
  uint64_t hpet_read = std::stoull(match[5].str(), nullptr, 16);
  Check(directory >= 0xE0000 && directory <= 0xFFFF0 && !(directory & 3) &&
            service >= 0xE0000 && service < 0x100000 && pci_host == host_bridge,
        "Incorrect BIOS32 PCI service or host bridge ID");
  auto header = ReadPhysical<16>(vm, directory, 'b');
  uint64_t checksum = 0;
  for (uint64_t byte : header)
    checksum += byte;
  Check(header[0] == '_' && header[1] == '3' && header[2] == '2' &&
            header[3] == '_' && header[9] == 1 && (checksum & 255) == 0,
        "Invalid SeaBIOS service directory header");

  auto values = ReadPhysical<6>(vm, counters + 16);
  const bool calibrated = ReadPhysical<1>(vm, counters + 64, 'b')[0];
  if (compiler_ready)
    Check(calibrated && values[0]>0 && values[1]==values[0]/1000 && values[2]>0,
          "The kernel did not complete TSC calibration before Adam startup");
  else
    Check(!calibrated && values[0]==2676302000 && values[1]==2676302 &&
              values[2]==2676302000,
          "The first TimeCal changed the default TSC frequency");
  if (hpet_enabled) {
    uint64_t period = ReadPhysical<1>(vm, 0xFED00000)[0] >> 32;
    uint64_t config = ReadPhysical<1>(vm, 0xFED00010)[0];
    uint64_t now = ReadPhysical<1>(vm, 0xFED000F0)[0];
    Check(period > 100000 && period < 1000000000 && (config & 1) &&
              values[3] == 1000000000000000ULL / period &&
              values[4] == 1000000000000ULL / period && values[5] < hpet_read &&
              hpet_read <= now,
          "HPET did not start with the advertised period");
  } else {
    Check(!values[3] && !values[4] && !values[5] && !hpet_read,
          "The clock reported HPET on a machine with HPET disabled");
  }
}

static void VerifyBootDrive(CMonitor &vm, const std::string &output,
                            const CBootMedia &media, bool mounted, bool slave)
{
  uint64_t drive = ReadPhysical<1>(vm, 0x100368)[0];
  if (!mounted) {
    Check(!drive &&
              output.find("Could not mount the boot DVD") != std::string::npos,
          "Expected boot to continue without a mounted DVD");
    return;
  }
  const std::regex report(
      R"(RedSea drive (0x[0-9a-f]+), port (0x[0-9a-f]+), unit (0x[0-9a-f]+), )"
      R"(root (0x[0-9a-f]+), kernel cluster (0x[0-9a-f]+), size (0x[0-9a-f]+), )"
      R"(hash (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, report),
        "The guest did not read the kernel file from the boot DVD");
  std::array<uint64_t, 7> fields;
  for (size_t i = 0; i < fields.size(); i++)
    fields[i] = std::stoull(match[i + 1].str(), nullptr, 16);
  Check(drive && fields ==
                     std::array<uint64_t, 7>{
                         drive, 0x170, slave, media.root, media.kernel_clus,
                         media.kernel_size, media.kernel_hash},
        "The guest read the wrong RedSea file or DVD drive");

  auto drv = ReadPhysical<14>(vm, drive);
  Check(drv[1] == 0x0001005456535644 && drv[2] == media.drive &&
            drv[3] == media.blocks && drv[6] == media.drive + 1 &&
            drv[7] == drv[6] && drv[8] == media.root &&
            drv[9] == media.drive + media.bitmap && drv[10] == 1 && drv[13],
        "Invalid mounted RedSea drive record");
  auto bd = ReadPhysical<6>(vm, drv[13]);
  auto geometry = ReadPhysical<3>(vm, drv[13] + 44);
  Check(bd[2] == 0x0000000556534442 && (bd[3] & 7) == 7 &&
            ((bd[3] >> 40) & 255) == slave && (bd[4] & 0xFFFFFFFF) == 0x170 &&
            (bd[5] & 0xFFFFFFFF) == 2048 && geometry[0] == media.drive &&
            geometry[2] == media.drive + media.blocks - 1,
        "Invalid ATAPI block device record");
}
