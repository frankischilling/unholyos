#pragma once

#include <bit>

constexpr uint64_t late_used = 0x2828, fault_used = 0x7E8;
constexpr uint64_t drive_pages = 7 + 9, drive_alloced = drive_pages * 512;
constexpr uint64_t drive_used = drive_alloced - 2 * 24 + 40 + 40 + 32 + 24;

struct CDefineList
{
  std::string_view name, data;
  size_t count;

  template <size_t Size>
  constexpr CDefineList(std::string_view list_name,
                        const char (&list_data)[Size], size_t list_count)
      : name(list_name), data(list_data, Size), count(list_count)
  {
  }
};

// Terry A. Davis's Kernel/KDefine.HC::SysDefinesLoad at the pinned revision.
// HolyC's escaped dollar in ST_FILE_UTIL_FLAGS is one decoded byte.
constexpr CDefineList system_defines[]{
    {"ST_OFF_ON", "Off\0On\0", 2},
    {"ST_HTT_TYPES",
     "ExportSysSym\0ImportSysSym\0DefineStr\0GlbVar\0"
     "Class\0IntType\0Funct\0Word\0DictWord\0KeyWord\0AsmKeyWord\0OpCode\0"
     "Reg\0File\0Module\0HelpFile\0Frame Ptr\0 \0 \0 \0 \0 \0 \0Private\0"
     "Public\0Export\0Import\0Imm\0Goto\0Res\0Unres\0Local\0",
     32},
    {"ST_DAYS_OF_WEEK",
     "Sunday\0Monday\0Tuesday\0Wednesday\0Thursday\0Friday\0Saturday\0", 7},
    {"ST_MONTHS",
     "January\0February\0March\0April\0May\0"
     "June\0July\0August\0September\0October\0November\0December\0",
     12},
    {"ST_FILE_ATTRS", "R\0H\0S\0V\0D\0A\0 \0 \0X\0T\0Z\0C\0F\0", 13},
    {"ST_FILE_UTIL_FLAGS",
     "r\0d\0i\0a\0c\0R\0p\0m\0x\0s\0"
     "D\0F\0T\0$\0S\0A\0J\0G\0Z\0O\0P\0f\0l\0lb\0la\0",
     25},
    {"ST_BLKDEV_TYPES", "NULL\0RAM\0ATA\0FILE_READ\0FILE_WRITE\0ATAPI\0", 6},
    {"ST_DRV_TYPES", "NULL\0REDSEA\0FAT32\0ISO9660\0NTFS\0UNKNOWN\0", 6},
    {"ST_COLORS",
     "BLACK\0BLUE\0GREEN\0CYAN\0"
     "RED\0PURPLE\0BROWN\0LTGRAY\0DKGRAY\0LTBLUE\0LTGREEN\0"
     "LTCYAN\0LTRED\0LTPURPLE\0YELLOW\0WHITE\0",
     16},
    {"ST_INT_NAMES",
     "Divide Error\0SingleStep\0NMI\0Breakpoint\0"
     "Overflow\0BOUND Range Exceeded\0Invalid Opcode\0No Math Coprocessor\0"
     "Double Fault\0Coprocessor Segment Fault\0Invalid TASK\0"
     "Segment Not Present\0Stk Segment Fault\0General Protection\0"
     "Page Fault\0 \0Math Fault\0Alignment Check\0Machine Check\0"
     "SIMD Exception\0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0"
     " \0 \0 \0 \0 \0 \0 \0 \0 \0 \0 \0MP Crash\0Wake\0Dbg\0",
     51}};

// Terry A. Davis's Compiler/CInit.HC::CmpLoadDefines at the pinned revision.
// Include the final implicit NUL so both terminators are checked.
constexpr CDefineList compiler_defines[]{
    {"ST_RAW_TYPES",
     " \0 \0I0\0U0\0I8\0U8\0I16\0U16\0I32\0U32\0I64\0U64\0"
     "F32\0UF32\0F64\0UF64\0",
     16},
    {"ST_NATURAL_TYPES", "I8\0U8\0I16\0U16\0I32\0U32\0I64\0U64\0F64\0String\0",
     10},
    {"ST_INT_SIZE_TYPES", "I8\0U8\0I16\0U16\0I32\0U32\0I64\0U64\0", 8},
    {"ST_TY_TYPES", "NULL\0STK\0IMM\0REG\0DISP\0SIB\0RIP\0", 7},
    {"ST_U8_REGS",
     "AL\0CL\0DL\0BL\0AH\0CH\0DH\0BH\0"
     "R8u8\0R9u8\0R10u8\0R11u8\0R12u8\0R13u8\0R14u8\0R15u8\0",
     16},
    {"ST_U8_REX_REGS",
     "AL\0CL\0DL\0BL\0RSPu8\0RBPu8\0RSIu8\0RDIu8\0"
     "R8u8\0R9u8\0R10u8\0R11u8\0R12u8\0R13u8\0R14u8\0R15u8\0",
     16},
    {"ST_U16_REGS",
     "AX\0CX\0DX\0BX\0SP\0BP\0SI\0DI\0"
     "R8u16\0R9u16\0R10u16\0R11u16\0R12u16\0R13u16\0R14u16\0R15u16\0",
     16},
    {"ST_U32_REGS",
     "EAX\0ECX\0EDX\0EBX\0ESP\0EBP\0ESI\0EDI\0"
     "R8u32\0R9u32\0R10u32\0R11u32\0R12u32\0R13u32\0R14u32\0R15u32\0",
     16},
    {"ST_U64_REGS",
     "RAX\0RCX\0RDX\0RBX\0RSP\0RBP\0RSI\0RDI\0"
     "R8\0R9\0R10\0R11\0R12\0R13\0R14\0R15\0",
     16},
    {"ST_MM_REGS", "MM0\0MM1\0MM2\0MM3\0MM4\0MM5\0MM6\0MM7\0", 8},
    {"ST_XMM_REGS", "XMM0\0XMM1\0XMM2\0XMM3\0XMM4\0XMM5\0XMM6\0XMM7\0", 8},
    {"ST_ARG_TYPES",
     "NONE\0REL8\0REL16\0REL32\0"
     "IMM8\0IMM16\0IMM32\0IMM64\0UIMM8\0UIMM16\0UIMM32\0UIMM64\0"
     "R8\0R16\0R32\0R64\0RM8\0RM16\0RM32\0RM64\0"
     "M8\0M16\0M32\0M64\0M1632\0M16N32\0M16N16\0M32N32\0"
     "MOFFS8\0MOFFS16\0MOFFS32\0MOFFS64\0"
     "AL\0AX\0EAX\0RAX\0CL\0DX\0 \0SREG\0"
     "SS\0DS\0ES\0FS\0GS\0CS\0ST0\0STI\0"
     "MM\0MM32\0MM64\0XMM\0XMM32\0XMM64\0XMM128\0XMM0\0",
     56},
    {"ST_SEG_REGS", "ES\0CS\0SS\0DS\0FS\0GS\0", 6},
    {"ST_FSTK_REGS", "ST0\0ST1\0ST2\0ST3\0ST4\0ST5\0ST6\0ST7\0", 8},
    {"ST_SPRITE_BITMAP_MENU",
     "Exit\0Main Menu\0Color\0Dither Color\0Width\0Point\0Line\0Arrow\0"
     "Rect\0Circle\0Text\0Text Box\0Text Diamond\0Flood Fill\0"
     "Flood Fill Not Color\0PolyLine\0PolyPoint\0Copy\0Delete\0Paste\0"
     "Paste Transparent\0Find and Replace\0Trim to Extents\0Add Outline\0"
     "Etch\0Undo\0Save GR\0", 27}};

constexpr CDefineList adam_defines[]{
    {"ST_RAINBOW_10",
     "BLACK\0BROWN\0RED\0LTRED\0YELLOW\0GREEN\0BLUE\0PURPLE\0LTGRAY\0WHITE\0",
     10},
    {"DD_OS_NAME_VERSION", "UnholyOS\0", 1},
    {"ST_DOC_CMDS",
     "TX\0CR\0SR\0TB\0PB\0CU\0MK\0PT\0CL\0PL\0LM\0RM\0HD\0FO\0ID\0FG\0"
     "BG\0FD\0BD\0WW\0HL\0BK\0IV\0UL\0SX\0SY\0CM\0AN\0LK\0BT\0"
     "DA\0CB\0LS\0MA\0MU\0HX\0TR\0SP\0IB\0IS\0SO\0HC\0ER\0", 43},
    {"ST_DOC_FLAGS",
     "T\0LEN\0A\0D\0HTML\0LE\0LM\0RE\0RM\0BI\0BP\0RT\0SX\0SY\0SCX\0U\0"
     "LC\0LIS\0RC\0RIS\0LX\0CX\0RX\0TY\0CY\0BY\0HL\0WW\0BK\0IV\0SEL\0UL\0"
     "TC\0PRY\0MRX\0WR\0L\0X\0Q\0FST\0B\0S\0BD\0C\0CA\0RD\0UD\0P\0M\0"
     "TRM\0Z\0H\0TR\0LS\0SK\0PU\0SIF\0FS\0NC\0DD\0DL\0DRT\0", 62},
    {"ST_LINK_TYPES",
     "FI\0FA\0FF\0FL\0MN\0PI\0PF\0PL\0BF\0DN\0HI\0AD\0AI\0AA\0AF\0AL\0", 16}};

constexpr CDefineList adam_startup_lists[]{
    {"ST_HOST_OSES", "Other\0Native\0Linux\0Windows\0", 4},
    {"ST_HOST_VMS", "Other\0Native\0VMware\0QEMU\0VirtualBox\0", 5},
    {"ST_RHYTHM_COMPLEXITY", "Simple\0Normal\0Complex\0", 3},
    {"ST_BIBLE_BOOKS", ST_BIBLE_BOOKS, 66},
    {"ST_BIBLE_BOOK_LINES", ST_BIBLE_BOOK_LINES, 67},
    {"ST_SPRITE_ELEM_TYPES",
     "End\0Color\0Dither Color\0"
     "Thick\0Planar Symmetry\0Transform On\0Transform Off\0Shift\0"
     "Point\0PolyPoint\0Line\0PolyLine\0Rect\0Rotated Rect\0"
     "Circle\0Ellipse\0Polygon\0BSpline2\0BSpline2 Closed\0"
     "BSpline3\0BSpline3 Closed\0"
     "Flood Fill\0Flood Fill Not Color\0BitMap\0Mesh\0Shiftable Mesh\0"
     "Arrow\0Text\0Text Box\0Text Diamond\0",
     30},
    {"ST_SPRITE_ELEM_CODES",
     "End\0Color\0Color\0"
     "Thick\0PlanarSymmetry\0Transform\0Transform\0Shift\0"
     "Pt\0PolyPt\0Line\0PolyLine\0Rect\0Rect\0"
     "Circle\0Ellipse\0Polygon\0BSpline2\0BSpline2\0BSpline3\0BSpline3\0"
     "FloodFill\0FloodFill\0BitMap\0Mesh\0Mesh\0"
     "Arrow\0Text\0TextBox\0TextDiamond\0",
     30}};

template <size_t Count>
constexpr std::array<uint64_t, 3>
DefineListTotals(const CDefineList (&lists)[Count])
{
  std::array<uint64_t, 3> totals{};
  for (const auto &list : lists) {
    totals[0] += list.count;
    totals[1] += list.data.size();
    totals[2] += 104 + ((list.name.size() + 24) & ~size_t{7}) + 24 +
                 ((list.data.size() + 23) & ~size_t{7}) + 16 + list.count * 8;
  }
  return totals;
}

static_assert(std::size(system_defines) == 10 &&
              DefineListTotals(system_defines) ==
                  std::array<uint64_t, 3>{170, 980, 4296});
static_assert(DefineListTotals(compiler_defines) ==
              std::array<uint64_t, 3>{234, 1193, 6024});
static_assert(std::size(adam_defines) == 5 &&
              DefineListTotals(adam_defines) ==
                  std::array<uint64_t, 3>{132, 436, 2488});

static bool GuestBytesEqual(CMonitor &vm, uint64_t address,
                            std::string_view expected)
{
  for (size_t offset = 0; offset < expected.size(); offset += 8) {
    auto word = ReadPhysical<1>(vm, address + offset)[0];
    for (size_t i = 0; i < 8 && offset + i < expected.size(); ++i, word >>= 8)
      if ((word & 255) != static_cast<uint8_t>(expected[offset + i]))
        return false;
  }
  return true;
}

struct CNativeSourceMap
{
  uint64_t link, lines, start, limit;
};

static uint64_t VerifyKernelSymbols(CMonitor &vm, uint64_t table_body,
                                    uint64_t owner, uint64_t &graphics,
                                    uint64_t &winmgr_slot, uint64_t &disk,
                                    uint64_t &key_device, uint64_t &god,
                                    const CCompilerState &compiler, bool desktop,
                                    const std::array<bool, 2> &native_maps,
                                    std::vector<CNativeSourceMap> &maps)
{
  uint64_t used = 0;
  std::set<uint64_t> seen_entries;
  std::array<uint64_t, 2> map_count{};
  bool kernel = false, hash_del = false, hash_src = false, put_str = false;
  std::array<bool, std::size(system_defines)> system_seen{};
  std::array<bool, std::size(compiler_defines)> compiler_seen{};
  std::array<bool, std::size(adam_defines)> adam_seen{};
  uint64_t system_define_used = 0, compiler_define_used = 0,
           adam_define_used = 0;
  constexpr uint64_t kernel_image = 0x7C00,
                     kernel_payload_begin = kernel_image + 32;
  const auto kernel_header = ReadPhysical<4>(vm, kernel_image);
  Check(kernel_header[2] >= 32 && kernel_header[2] <= kernel_header[3] &&
            kernel_header[3] <= 0x96600 - kernel_image,
        "Invalid kernel payload bounds for definition literals");
  const auto kernel_payload_end = kernel_image + kernel_header[2];
  for (uint64_t i = 0; i < 1024; i += 64) {
    auto buckets = ReadPhysical<64>(vm, table_body + i * 8);
    for (size_t j = 0; j < buckets.size(); j++) {
      for (uint64_t addr = buckets[j]; addr;) {
        Check(addr >= 16 && seen_entries.insert(addr).second, "Bad boot hash chain");
        auto entry = ReadPhysical<11>(vm, addr - 16);
        auto type = static_cast<uint32_t>(entry[4]);
        bool module = type == 0x01004000;
        bool define = type == 4;
        bool imported = type == 2 && !compiler.unresolved.empty();
        Check((module || define || imported || type == 0x08000001) &&
                  entry[0] == owner &&
                  entry[1] == (module     ? 64u
                               : define   ? 104u
                               : imported ? 120u
                                          : 88u) &&
                  entry[3] >= 16,
              "Invalid boot symbol allocation");
        auto name = ReadPhysical<2>(vm, entry[3] - 16);
        Check(name[0] == owner && name[1] >= 24 && name[1] <= 80 &&
                  !(name[1] & 7),
              "Invalid boot symbol name allocation");
        std::string str;
        bool ended = false;
        for (uint64_t k = 0; k < name[1] - 16 && !ended; k += 8) {
          uint64_t bytes = ReadPhysical<1>(vm, entry[3] + k)[0];
          for (unsigned b = 0; b < 8; b++, bytes >>= 8) {
            if (!(bytes & 255)) {
              ended = true;
              break;
            }
            str.push_back(static_cast<char>(bytes));
          }
        }
        Check(ended && !str.empty() &&
                  ((str.size() + 24) & ~size_t{7}) == name[1],
              "Invalid boot symbol name");
        uint64_t hash = 0;
        for (unsigned char ch : str)
          hash = std::rotl(hash, 1) + ch;
        hash += (hash >> 16) + ((hash >> 15) & 1);
        Check((hash & 1023) == i + j, "Boot symbol in the wrong bucket");
        if (imported)
          Check(str == compiler.unresolved,
                "Unexpected unresolved boot symbol");
        if (define) {
          const auto system_define =
              std::find_if(std::begin(system_defines), std::end(system_defines),
                           [&](const auto &list) { return list.name == str; });
          const auto compiler_define = std::find_if(
              std::begin(compiler_defines), std::end(compiler_defines),
              [&](const auto &list) { return list.name == str; });
          const auto adam_define =
              std::find_if(std::begin(adam_defines), std::end(adam_defines),
                           [&](const auto &list) { return list.name == str; });
          const bool system_list = system_define != std::end(system_defines);
          const bool compiler_list =
              compiler_define != std::end(compiler_defines);
          const bool adam_list = adam_define != std::end(adam_defines);
          Check(system_list || compiler_list || adam_list,
                "Unexpected boot definition");
          Check(system_list ||
                    (compiler_list ? compiler.init_started : compiler.initialized),
                "Definition was created before its initialization phase");
          const auto &expected = system_list     ? *system_define
                                 : compiler_list ? *compiler_define
                                                 : *adam_define;
          auto &seen =
              system_list
                  ? system_seen[system_define - std::begin(system_defines)]
              : compiler_list
                  ? compiler_seen[compiler_define -
                                  std::begin(compiler_defines)]
                  : adam_seen[adam_define - std::begin(adam_defines)];
          Check(!seen, "Duplicate boot definition");
          seen = true;
          auto def = ReadPhysical<11>(vm, addr);
          const uint64_t entries = expected.count,
                         data_size = expected.data.size();
          Check(def[10] == entries && def[3] >= 16 && def[8] >= 16 &&
                    def[9] >= 16,
                "Invalid boot definition");
          const auto link = ReadPhysical<2>(vm, def[3] - 16);
          const auto data = ReadPhysical<2>(vm, def[8] - 16);
          const auto index = ReadPhysical<2>(vm, def[9] - 16);
          Check(link == std::array<uint64_t, 2>{owner, 24} &&
                    data == std::array<uint64_t, 2>{owner,
                                                    (data_size + 23) & ~7ULL} &&
                    index == std::array<uint64_t, 2>{owner, 16 + entries * 8},
                "Invalid boot definition allocation");
          constexpr char source_link[] = "AD:0x0";
          Check(!def[4] && !def[5] && !def[6] && !def[7] &&
                    GuestBytesEqual(vm, def[3],
                                    {source_link, sizeof(source_link)}) &&
                    GuestBytesEqual(vm, def[8], expected.data),
                "Boot definition data or source link differs");
          const auto source = ReadPhysical<1>(vm, def[9])[0];
          const auto literal_begin =
              compiler_list ? compiler.payload_begin : kernel_payload_begin;
          const auto literal_end =
              compiler_list ? compiler.payload_end : kernel_payload_end;
          Check(source >= literal_begin && source <= literal_end &&
                    data_size <= literal_end - source &&
                    GuestBytesEqual(vm, source, expected.data),
                "Boot definition index does not retain its owning module "
                "literal");
          size_t offset = 0;
          for (size_t n = 0; n < entries; ++n) {
            Check(ReadPhysical<1>(vm, def[9] + n * 8)[0] == source + offset,
                  "Boot definition index offset differs");
            const auto end = expected.data.find('\0', offset);
            Check(end != std::string_view::npos,
                  "Boot definition expectation is unterminated");
            offset = end + 1;
          }
          Check(offset + 1 == data_size,
                "Boot definition count omits list bytes");
          auto &definition_used = system_list     ? system_define_used
                                  : compiler_list ? compiler_define_used
                                                  : adam_define_used;
          definition_used += entry[1] + name[1] + link[1] + data[1] + index[1];
          used += link[1] + data[1] + index[1];
        }
        if (type == 0x08000001 && (entry[5] || entry[7])) {
          const auto source = entry[5], map = entry[7], value = entry[10];
          const bool in_kernel =
              kernel_payload_begin <= value && value < kernel_payload_end;
          Check(source && map && native_maps[!in_kernel] &&
                    (in_kernel || (compiler.payload_begin <= value &&
                                   value < compiler.payload_end)),
                "Unexpected native source map");
          maps.push_back({source, map, value,
                          in_kernel ? kernel_payload_end : compiler.payload_end});
          ++map_count[!in_kernel];
        }
        kernel |= module && str == "/Kernel/Kernel";
        hash_del |= !module && str == "HashDel";
        hash_src |= !module && str == "HashSrcFileSet";
        put_str |= !module && str == "PUT_STR";
        if (type == 0x08000001 && str == "dbg") {
          const auto cache = ReadPhysical<1>(
              vm, entry[10] + offsetof(CDbgGlbls, fun_seg_cache))[0];
          used += VerifyCompilerAllocation(
              vm, cache, owner, FUN_SEG_CACHE_SIZE * sizeof(CFunSegCache));
        }
        if (type == 0x08000001 && str == "winmgr") {
          const auto timing = ReadPhysical<1>(vm, entry[10] + offsetof(CWinMgrGlbls, t))[0];
          if (desktop)
            used += VerifyCompilerAllocation(vm, timing, owner, sizeof(CWinMgrTimingGlbls));
          else
            Check(!timing, "Window timing initialized before desktop startup");
        }
        if (type == 0x08000001 && str == "gr")
          graphics = ReadPhysical<1>(vm, addr + 64)[0];
        if (type == 0x08000001 && str == "sys_winmgr_task")
          winmgr_slot = ReadPhysical<1>(vm, addr + 64)[0];
        if (type == 0x08000001 && str == "keydev")
          key_device = ReadPhysical<1>(vm, addr + 64)[0];
        if (type == 0x08000001 && str == "god")
          god = ReadPhysical<1>(vm, addr + 64)[0];
        if (type == 0x08000001 && str == "blkdev") {
          Check(!disk, "Duplicate boot block device symbol");
          disk = ReadPhysical<1>(vm, addr + 64)[0];
        }
        used += entry[1] + name[1];
        addr = entry[2];
      }
    }
  }
  Check(kernel && hash_del && hash_src && put_str && graphics && winmgr_slot &&
            disk && key_device && god,
        "Missing boot symbols");
  Check(std::all_of(system_seen.begin(), system_seen.end(),
                    [](bool seen) { return seen; }) &&
            system_define_used == 4296,
        "System definitions or their allocation total differ");
  Check(
      std::all_of(compiler_seen.begin(), compiler_seen.end(),
                  [&](bool seen) { return seen == compiler.init_started; }) &&
          compiler_define_used == (compiler.init_started ? 6024u : 0u),
      "Compiler definitions or their allocation total differ by startup phase");
  Check(std::all_of(adam_seen.begin(), adam_seen.end(),
                    [&](bool seen) { return seen == compiler.initialized; }) &&
            adam_define_used == (compiler.initialized ? DefineListTotals(adam_defines)[2] : 0u),
        "Adam definitions or their allocation total differ by startup phase");
  std::cout << "Verified system definitions " << std::size(system_defines)
            << ", heap bytes " << system_define_used << '\n';
  std::cout << "Verified compiler definitions "
            << (compiler.init_started ? std::size(compiler_defines) : 0)
            << ", heap bytes " << compiler_define_used << '\n';
  std::cout << "Verified Adam definitions "
            << (compiler.initialized ? std::size(adam_defines) : 0) << ", heap bytes "
            << adam_define_used << '\n';
  Check((map_count[0] != 0) == native_maps[0] &&
            (map_count[1] != 0) == native_maps[1],
        "Missing native source maps from boot media");
  return used;
}

using BlockRanges = std::vector<std::pair<uint64_t, uint64_t>>;

struct CTestHeap
{
  BlockRanges ranges;
  uint64_t alloced, used;
};

static CTestHeap VerifyHeap(CMonitor &vm, uint64_t heap, uint64_t pool,
                            uint64_t task)
{
  auto hc = ReadPhysical<12>(vm, heap);
  constexpr uint64_t page = 512;
  const uint64_t head = heap + 0x30;
  Check(hc[0] == pool && hc[1] == 0x56536348 && !hc[2] && hc[5] == task &&
            hc[4] <= hc[3] && hc[10] == heap + 0x48 && hc[11] == hc[10],
        "Invalid task heap controller");
  CTestHeap result{{}, hc[3], hc[4]};
  uint64_t prev = head, bytes = 0;
  bool mergeable = !hc[8], malloc_free = !hc[9];
  for (uint64_t addr = hc[6]; addr != head;) {
    Check(addr && !(addr & (page - 1)) && bytes < result.alloced,
          "Task heap block outside its allocation");
    auto block = ReadPhysical<3>(vm, addr);
    uint64_t size = (block[2] >> 32) * page;
    Check(block[1] == prev && static_cast<uint32_t>(block[2]) == 0x7355424D &&
              size && size <= result.alloced - bytes,
          "Invalid task heap block");
    result.ranges.emplace_back(addr, addr + size);
    bytes += size;
    mergeable |= addr == hc[8];
    malloc_free |= hc[9] >= addr + 24 && hc[9] <= addr + size - 16 && !(hc[9] & 7);
    prev = addr;
    addr = block[0];
  }
  Check(bytes == result.alloced && prev == hc[7] && mergeable && malloc_free,
        "Invalid task heap accounting or links");
  return result;
}

static void VerifyAdamClassRecords(CMonitor &vm, uint64_t class_table,
                                   uint64_t code_heap, uint64_t data_heap,
                                   const CTestHeap &code, const CTestHeap &data,
                                   uint64_t inherited_table)
{
  auto contains = [](const BlockRanges &ranges, uint64_t address,
                     uint64_t bytes) {
    return std::any_of(ranges.begin(), ranges.end(), [&](const auto &range) {
      return address >= range.first && address <= range.second &&
             bytes <= range.second - address;
    });
  };
  auto allocation = [&](uint64_t address, uint64_t bytes, uint64_t owner,
                        const BlockRanges &ranges) {
    const auto size = CompilerAllocationSize(bytes);
    Check(address >= 16 && contains(ranges, address - 16, size) &&
              ReadPhysical<2>(vm, address - 16) ==
                  std::array<uint64_t, 2>{owner, size},
          "Startup class metadata has the wrong allocation or owner");
  };
  auto table_header = [&](uint64_t address) {
    allocation(address, 32, data_heap, data.ranges);
    const auto header = ReadPhysical<4>(vm, address);
    Check(header[1] == 1023 && !header[2], "Invalid startup class hash table");
    allocation(header[3], 1024 * 8, data_heap, data.ranges);
    return header;
  };
  const auto classes = table_header(class_table);
  Check(classes[0] == inherited_table,
        "Startup class table inherited the wrong symbols");
  constexpr std::string_view views[]{"U16", "I16", "U32", "I32", "U64", "I64"};
  constexpr std::string_view records[]{"Complex",
                                       "COrder2D3",
                                       "CMass",
                                       "CSpring",
                                       "CMathODE",
                                       "CCntsGlbls",
                                       "CHash",
                                       "CHashGeneric",
                                       "CDbgInfo",
                                       "CHashSrcSym",
                                       "CHashDefineStr",
                                       "CHashTable",
                                       "CArrayDim",
                                       "CMemberLstMeta",
                                       "CMemberLst",
                                       "CHashClass",
                                       "CHashFun",
                                       "CMemE820",
                                       "CJob",
                                       "CJobCtrl",
                                       "CDoc",
                                       "CDocEntryBase",
                                       "CDocEntry",
                                       "CDocBin",
                                       "CDocUndo",
                                       "CEdFileName",
                                       "CEdFileLink", "CEdFileAnchorLink", "CEdFileFindLink",
                                       "CEdFileLineLink", "CEdManPageLink", "CEdAddrLink",
                                       "CEdPlaceAnchor", "CEdBibleLink", "CEdDefLink",
                                       "CEdText", "CEdTree", "CEdSong", "CEdHtmlCode",
                                       "CEdPageSetting1", "CEdPageSetting2", "CEdCursorMovement",
                                       "CEdFindText",
                                       "CEdLineGoTo",
                                       "CInsReg",
                                       "CProgress",
                                       "CQue",
                                       "CFifoU8",
                                       "CFifoI64",
                                       "CDate",
                                       "CDateStruct",
                                       "CBinFile",
                                       "CDirEntry",
                                       "CDirContext",
                                       "CDrv",
                                       "CFreeLst",
                                       "CBlkDev",
                                       "CFile",
                                       "CBlkDevGlbls",
                                       "CCacheBlk",
                                       "CMBRPrt",
                                       "CMasterBoot",
                                       "CATARep",
                                       "CExcept",
                                       "CMemUnused",
                                       "CMemUsed",
                                       "CMemBlk",
                                       "CBlkPool",
                                       "CHeapCtrl",
                                       "CTaskStk",
                                       "CFunSegCache",
                                       "CMPCrash",
                                       "CDbgGlbls",
                                       "CBpt",
                                       "CSema",
                                       "CKbdStateGlbls",
                                       "CKeyDevEntry",
                                       "CKeyDevGlbls",
                                       "CHashAC",
                                       "CAutoCompleteGlbls",
                                       "CAutoCompleteDictGlbls",
                                       "CTextGlbls",
                                       "CD3I64",
                                       "CD3",
                                       "CMsStateGlbls",
                                       "CMsHardStateGlbls",
                                       "CGridGlbls",
                                       "CBGR24",
                                       "CBGR48",
                                       "CFileBMP",
                                       "CColorROPU16",
                                       "CColorROPU32",
                                       "CD3I32",
                                       "CGrSym",
                                       "CDC",
                                       "CGrGlbls",
                                       "CWinMgrTimingGlbls",
                                       "CWinMgrGlbls",
                                       "CMeshTri",
                                       "CSpriteBase",
                                       "CSpriteColor",
                                       "CSpriteDitherColor",
                                       "CSpriteT",
                                       "CSpritePt",
                                       "CSpritePtRad",
                                       "CSpritePtPt",
                                       "CSpritePtPtAng",
                                       "CSpritePtWH",
                                       "CSpritePtWHU8s",
                                       "CSpritePtWHAng",
                                       "CSpritePtWHAngSides",
                                       "CSpriteNumU8s",
                                       "CSpriteNumPtU8s",
                                       "CSpritePtStr",
                                       "CSpriteMeshU8s",
                                       "CSpritePtMeshU8s",
                                       "CSprite",
                                       "CAUData",
                                       "CSndData",
                                       "CScrnCastGlbls",
                                       "CMusicGlbls",
                                       "CSndWaveCtrl",
                                       "CSoundEffectFrame",
                                       "CGodGlbls",
                                       "CMakeSongSettings",
                                       "CTaskSettings",
                                       "CMenuEntry",
                                       "CMenu",
                                       "CCtrl",
                                       "CWinScroll",
                                       "CViewAngles",
                                       "CTransformForm",
                                       "CCtrlBttnState",
                                       "CTemplateCSSlider",
                                       "CTemplateCS",
                                       "CArcCompress",
                                       "CArcEntry",
                                       "CArcCtrl",
                                       "CCPU",
                                       "CTaskDying",
                                       "CTSS",
                                       "CCmpGlbls",
                                       "CTask"};
  constexpr size_t class_count = std::size(compiler_internal_types) +
                                 std::size(views) + std::size(records);
  static_assert(class_count == 166);
  std::map<std::string, uint32_t> expected;
  for (const auto &type : compiler_internal_types)
    expected.emplace(type.name, 0x20);
  for (auto name : views)
    expected.emplace(name, 0x10);
  for (auto name : records)
    expected.emplace(name, 0x01000010);
  std::set<uint64_t> seen;
  uint64_t used = 0;
  for (uint64_t bucket = 0; bucket < 1024; bucket += 64) {
    const auto entries = ReadPhysical<64>(vm, classes[3] + bucket * 8);
    for (size_t i = 0; i < entries.size(); ++i)
      for (auto address = entries[i]; address;) {
        Check(seen.size() < 1024 && seen.insert(address).second &&
                  (contains(code.ranges, address, 24) ||
                   contains(data.ranges, address, 24)),
              "Invalid or repeated startup class hash entry");
        const auto entry = ReadPhysical<3>(vm, address);
        const auto type = uint32_t(entry[2]);
        if ((type & 0x1FFFF) == 0x10 || (type & 0x1FFFF) == 0x20) {
          allocation(address, 5 * 128, code_heap, code.ranges);
          Check(entry[1] >= 16 && contains(data.ranges, entry[1] - 16, 16),
                "Startup class name is outside its data heap");
          const auto name_header = ReadPhysical<2>(vm, entry[1] - 16);
          Check(name_header[0] == data_heap && name_header[1] >= 24 &&
                    name_header[1] <= 64 && !(name_header[1] & 7) &&
                    contains(data.ranges, entry[1] - 16, name_header[1]),
                "Invalid startup class name allocation");
          std::string name;
          bool ended = false;
          for (uint64_t offset = 0; offset < name_header[1] - 16 && !ended;
               offset += 8) {
            auto word = ReadPhysical<1>(vm, entry[1] + offset)[0];
            for (unsigned byte = 0; byte < 8; ++byte, word >>= 8) {
              if (!(word & 255)) {
                ended = true;
                break;
              }
              name.push_back(char(word));
            }
          }
          const auto found = expected.find(name);
          Check(ended && found != expected.end() && found->second == type &&
                    CompilerAllocationSize(name.size() + 1) == name_header[1],
                ("Unexpected, duplicated or mistyped startup class " + name).c_str());
          uint64_t hash = 0;
          for (unsigned char ch : name)
            hash = std::rotl(hash, 1) + ch;
          hash += (hash >> 16) + ((hash >> 15) & 1);
          Check((hash & 1023) == bucket + i,
                "Startup class is in the wrong hash bucket");
          const auto block = ReadPhysical<80>(vm, address);
          if (name == "COrder2D3")
            Check(block[8] == 48, "Startup ODE state has the wrong size");
          if (name == "CMass")
            Check(block[8] == 104, "Startup ODE mass has the wrong size");
          if (name == "CSpring")
            Check(block[8] == 80, "Startup ODE spring has the wrong size");
          if (name == "CMathODE")
            Check(block[8] == 368, "Startup ODE record has the wrong size");
          if (name == "CProgress")
            Check(block[8] == 80, "Startup CProgress record has the wrong size");
          if (name == "CHashAC" || name == "CAutoCompleteGlbls")
            Check(block[8] == (name == "CHashAC" ? 32 : 232),
                  "Startup AutoComplete record has the wrong size");
          if (name == "CCmpGlbls")
            Check(block[8] == 536, "Startup CCmpGlbls record has the wrong size");
          if (name == "CCtrlBttnState")
            Check(block[8] == 40, "Startup button state has the wrong size");
          if (name == "CTemplateCSSlider" || name == "CTemplateCS")
            Check(block[8] == (name == "CTemplateCSSlider" ? 32 : 56),
                  "Startup slider template record has the wrong size");
          if (name == "CTransformForm")
            Check(block[8] == 72, "Startup transform form has the wrong size");
          if (name == "CArcCompress")
            Check(block[8] == 17, "Startup archive header has the wrong size");
          if (name == "CFileBMP" || name == "CBGR24")
            Check(block[8] == (name == "CFileBMP" ? 118 : 4),
                  "Startup bitmap record has the wrong size");
          if (name == "CArcEntry")
            Check(block[8] == 16, "Startup archive entry has the wrong size");
          if (name == "CArcCtrl")
            Check(block[8] == 98456, "Startup archive control has the wrong size");
          if (name == "CMBRPrt")
            Check(block[8] == 16, "Startup partition entry has the wrong size");
          if (name == "CMasterBoot")
            Check(block[8] == 512, "Startup MBR record has the wrong size");
          if (name == "CATARep")
            Check(block[8] == 56, "Startup ATA report record has the wrong size");
          if (name == "CMemE820")
            Check(block[8] == 20, "Startup E820 record has the wrong size");
          if (name == "CDocEntryBase")
            Check(block[8] == 88, "Startup CDocEntryBase record has the wrong size");
          if (name == "CEdFindText")
            Check(block[8] == 304, "Startup find form has the wrong size");
          if (name == "CEdLineGoTo")
            Check(block[8] == 8, "Startup line form has the wrong size");
          if (name == "CDocUndo")
            Check(block[8] == 48, "Startup undo record has the wrong size");
          if (name == "CDbgInfo")
            Check(block[8] == 12, "Startup CDbgInfo record has the wrong size");
          if (name == "CTaskStk")
            Check(block[8] == sizeof(CTaskStk),
                  "Startup CTaskStk record has the wrong size");
          if (name == "CFunSegCache")
            Check(block[8] == sizeof(CFunSegCache),
                  "Startup CFunSegCache record has the wrong size");
          if (name == "CMPCrash")
            Check(block[8] == sizeof(CMPCrash),
                  "Startup CMPCrash record has the wrong size");
          if (name == "CDbgGlbls")
            Check(block[8] == sizeof(CDbgGlbls),
                  "Startup CDbgGlbls record has the wrong size");
          if (name == "CBpt")
            Check(block[8] == sizeof(CBpt), "Startup CBpt record has the wrong size");
          if (name == "CSema")
            Check(block[8] == sizeof(CSema), "Startup CSema record has the wrong size");
          if (name == "CSoundEffectFrame")
            Check(block[8] == 14,
                  "Startup CSoundEffectFrame record has the wrong size");
          if (name == "CSndWaveCtrl")
            Check(block[8] == 72,
                  "Startup CSndWaveCtrl record has the wrong size");
          if (name == "CGodGlbls")
            Check(block[8] == 65, "Startup CGodGlbls record has the wrong size");
          if (name == "CMakeSongSettings")
            Check(block[8] == 26, "Startup song settings record has the wrong size");
          if (name == "CMeshTri")
            Check(block[8] == 16, "Startup mesh triangle has the wrong size");
          if (name == "CSpriteBase")
            Check(block[8] == 1, "Startup sprite base has the wrong size");
          if (name == "CSpritePt" || name == "CSpritePtStr")
            Check(block[8] == 9, "Startup sprite point has the wrong size");
          if (name == "CSpriteMeshU8s")
            Check(block[8] == 9, "Startup mesh header has the wrong size");
          if (name == "CSpritePtMeshU8s")
            Check(block[8] == 21, "Startup shiftable mesh header has the wrong size");
          Check(((block[10] >> 32) & 255) == 0,
                "Startup class base has pointer stars");
          for (uint64_t stars = 1; stars <= 4; ++stars) {
            std::array<uint64_t, 16> companion{};
            companion[2] = 0x10;
            companion[8] = 8;
            companion[10] = (stars << 32) | (10ULL << 40);
            Check(std::equal(companion.begin(), companion.end(),
                             block.begin() + stars * 16),
                  "Startup class pointer companion differs");
          }
          expected.erase(found);
          used += CompilerAllocationSize(5 * 128);
        }
        address = entry[0];
      }
  }
  Check(expected.empty() && used == class_count * 656,
        "Adam class usage differs from its owned class records");
  std::cout << "Verified Adam startup class records " << class_count
            << ", code heap bytes " << used << '\n';
}

// Count the persistent compiler graph from actual allocation headers rather
// than using the guest's reported startup delta as the expected total.
class CAdamSourceAllocations
{
public:
  CAdamSourceAllocations(CMonitor &vm, const fs::path &dir,
                         uint64_t code_owner, uint64_t data_owner,
                         const CTestHeap &code, const CTestHeap &data)
      : vm(vm), dir(dir), owners{code_owner, data_owner},
        heaps{&code, &data}
  {
  }

  std::array<uint64_t, 2> Verify(uint64_t table, uint64_t classes,
                                 uint64_t kernel,
                                 std::span<const CNativeSourceMap> maps)
  {
    VerifyTable(table, classes, false);
    VerifyTable(classes, kernel, true);
    Check(sources.size() == 25, "Missing original Adam startup functions");
    Check(startup_defines.size() == 10, "Missing Adam startup defines");
    Check(home_functions.size() == 2 && home_functions == home_exports,
          "Adam startup hooks did not bind to their native exports");
    std::cout << "Verified Adam source functions " << sources.size()
              << ", owned code allocations " << used[0]
              << ", owned data allocations " << used[1] << '\n';
    if (!maps.empty()) {
      const auto before = used[1];
      for (const auto &map : maps)
        NativeMap(map);
      std::cout << "Verified native source maps " << maps.size()
                << ", heap bytes " << used[1] - before << '\n';
    }
    return used;
  }

private:
  CMonitor &vm;
  const fs::path &dir;
  uint64_t owners[2];
  const CTestHeap *heaps[2];
  std::array<uint64_t, 2> used{};
  std::map<uint64_t, uint64_t> allocations;
  std::map<uint64_t, Bytes> snapshots;
  std::set<std::string> sources;
  std::set<std::string> startup_defines;
  std::map<std::string, uint64_t> home_functions, home_exports;

  static bool HomeStartUpName(const std::string &name)
  {
    return name == "UserStartUp" || name == "SrvStartUp";
  }

  static bool Contains(const std::pair<uint64_t, uint64_t> &range,
                       uint64_t address, uint64_t size)
  {
    return address >= range.first && address <= range.second &&
           size <= range.second - address;
  }

  template <size_t N> std::array<uint64_t, N> Read(uint64_t address)
  {
    for (auto *heap : heaps)
      for (auto range : heap->ranges)
        if (Contains(range, address, N * 8)) {
          if (range.second - range.first >= 16 * 1024 * 1024)
            return ReadPhysical<N>(vm, address);
          auto it = snapshots.find(range.first);
          if (it == snapshots.end())
            it = snapshots.emplace(range.first, CaptureCompilerMemory(
                vm, dir / "adam-heap-block.bin", range.first,
                range.second - range.first)).first;
          std::array<uint64_t, N> words{};
          for (size_t i = 0; i < N; ++i)
            words[i] = ReadLE(it->second, address - range.first + i * 8, 8);
          return words;
        }
    throw std::runtime_error("Adam metadata points outside its heaps");
  }

  uint64_t Allocation(uint64_t address, unsigned kind, uint64_t requested = 0)
  {
    Check(address >= 16 && !(address & 7), "Invalid Adam allocation address");
    const auto head = address - 16;
    const auto header = Read<2>(head);
    const auto size = header[1];
    if (!(header[0] == owners[kind] && size >= 16 && !(size & 7) &&
          size < 16 * 1024 * 1024 &&
          (!requested || size == CompilerAllocationSize(requested)) &&
          std::any_of(heaps[kind]->ranges.begin(), heaps[kind]->ranges.end(),
                      [&](auto range) { return Contains(range, head, size); }))) {
      std::ostringstream message;
      message << "Adam allocation 0x" << std::hex << address << " owner 0x"
              << header[0] << " expected 0x" << owners[kind] << std::dec
              << ", size " << size << ", requested " << requested;
      throw std::runtime_error(message.str());
    }
    auto next = allocations.lower_bound(head);
    Check((next == allocations.end() || size <= next->first - head) &&
              (next == allocations.begin() ||
               std::prev(next)->second <= head),
          "Repeated or overlapping Adam startup allocation");
    allocations.emplace_hint(next, head, head + size);
    used[kind] += size;
    return size - 16;
  }

  void String(uint64_t address)
  {
    if (!address)
      return;
    const auto size = Allocation(address, 1);
    bool ended = false;
    for (uint64_t i = 0; i < size && !ended; i += 8) {
      auto word = Read<1>(address + i)[0];
      for (unsigned b = 0; b < 8; ++b, word >>= 8)
        if (!(word & 255)) {
          ended = true;
          break;
        }
    }
    Check(ended, "Unterminated Adam startup string");
  }

  void NativeMap(const CNativeSourceMap &map)
  {
    String(map.link);
    constexpr uint64_t fl = uint64_t('F') | (uint64_t('L') << 8) |
                            (uint64_t(':') << 16);
    Check((Read<1>(map.link)[0] & 0xFFFFFF) == fl,
          "Invalid native source link");
    const auto bounds = Read<2>(map.lines);
    const CDbgInfo info{uint32_t(bounds[0]), uint32_t(bounds[0] >> 32),
                        {uint32_t(bounds[1])}};
    const auto size = info.Size();
    Check(info.min_line && size && info.body[0] == map.start,
          "Native source map does not start at the exported address");
    Allocation(map.lines, 1, size);

    const auto sentinel = map.lines + size - sizeof(uint32_t);
    const auto end = uint32_t(Read<1>(sentinel & ~uint64_t{7})[0] >>
                              ((sentinel & 4) * 8));
    Check(map.start < end && end <= map.limit,
          "Native source map runs outside its module");
    for (uint64_t address = map.lines + offsetof(CDbgInfo, body);
         address < sentinel; address += sizeof(uint64_t)) {
      const auto pair = Read<1>(address)[0];
      const uint32_t first = pair, second = pair >> 32;
      Check((!first || (map.start <= first && first < end)) &&
                (address + sizeof(uint32_t) == sentinel || !second ||
                 (map.start <= second && second < end)),
            "Native source line address runs outside its function");
    }
  }

  void Dimensions(uint64_t address)
  {
    while (address) {
      Allocation(address, 1, 24);
      address = Read<3>(address)[0];
    }
  }

  void Members(uint64_t address, unsigned depth)
  {
    Check(depth < 16, "Recursive Adam callback metadata");
    while (address) {
      Allocation(address, 1, 144);
      const auto member = Read<18>(address);
      String(member[5]);
      Dimensions(member[12]);
      const auto flags = uint16_t(member[9] >> 32);
      if (flags & 4)
        String(member[16]);
      if (flags & 8)
        Callback(member[17], depth + 1);
      if (flags & 64)
        Allocation(member[15], 1);
      for (auto meta = member[8]; meta;) {
        Allocation(meta, 1, 32);
        const auto record = Read<4>(meta);
        String(record[1]);
        if (record[2] & 1)
          String(record[3]);
        meta = record[0];
      }
      address = member[0];
    }
  }

  void Callback(uint64_t pointer, unsigned depth)
  {
    Check(pointer >= 168, "Missing Adam callback metadata");
    const auto stars = uint8_t(Read<1>(pointer + 80)[0] >> 32);
    Check(stars && stars <= 4 && pointer >= stars * 168,
          "Invalid Adam callback pointer companion");
    const auto base = pointer - stars * 168;
    FunctionRecord(base);
    const auto fun = Read<21>(base);
    Check((fun[2] & 0x1FFFF) == 0x40 && !fun[19],
          "Invalid Adam callback signature");
    Members(fun[11], depth);
  }

  void FunctionRecord(uint64_t address)
  {
    Allocation(address, 0, 5 * 168);
    for (uint64_t stars = 1; stars <= 4; ++stars) {
      const auto pointer = Read<21>(address + stars * 168);
      Check(pointer[2] == 0x40 && pointer[8] == 8 &&
                pointer[10] == ((10ULL << 40) | (stars << 32)),
            "Invalid Adam function pointer companion");
      for (size_t i = 0; i < pointer.size(); ++i)
        if (i != 2 && i != 8 && i != 10)
          Check(!pointer[i], "Unexpected Adam function companion storage");
    }
  }

  void SourceFunction(const std::string &name,
                      const std::array<uint64_t, 21> &fun)
  {
    static const std::map<std::string, std::string_view> expected{
        {"R2P", "AMath"}, {"P2R", "AMath"}, {"Wrap", "AMath"},
        {"DistSqrI64", "AMath"}, {"ASin", "AMath"}, {"ACos", "AMath"},
        {"Sinh", "AMath"}, {"Cosh", "AMath"}, {"CAdd", "AMath"},
        {"CSub", "AMath"}, {"CMul", "AMath"}, {"CDiv", "AMath"},
        {"CScale", "AMath"}, {"CCopy", "AMath"}, {"CEqu", "AMath"},
        {"CPoly", "AMath"}, {"TaskMemAlloced", "AMem"},
        {"TaskMemUsed", "AMem"}, {"HeapRep", "AMem"},
        {"IsInHeapCtrl", "AMem"}, {"HeapCtrlWalk", "AMem"},
        {"IsInHeap", "AMem"}, {"HeapWalk", "AMem"},
        {"TaskRepTask", "TaskRep"}, {"TaskRep", "TaskRep"}};
    auto it = expected.find(name);
    Check(it != expected.end() && sources.insert(name).second,
          "Unexpected or duplicate original Adam function");
    const auto link = ReadGuestName(vm, fun[3]);
    Check(link.starts_with("FL:") &&
              link.find("/Adam/" + std::string(it->second) + ".HC,") !=
                  std::string::npos &&
              !(uint16_t(fun[10] >> 48) & 0x3001) &&
              bool(fun[2] & 0x01000000) == (name != "TaskRepTask"),
          "Adam function did not retain its original source and definition");
    const auto code_size = Allocation(fun[19], 0);
    const auto map = fun[5];
    Check(map, "Adam function has no source line table");
    const auto range = Read<1>(map)[0];
    const uint64_t min = uint32_t(range), max = range >> 32;
    Check(min && max >= min, "Invalid Adam source line range");
    const auto lines = max - min + 1;
    Allocation(map, 1, 8 + (lines + 1) * 4);
    auto address = [&](uint64_t index) {
      const auto pair = Read<1>(map + 8 + (index / 2) * 8)[0];
      return uint32_t(pair >> ((index % 2) * 32));
    };
    const uint64_t first = address(0), end = address(lines);
    Check(first == fun[19] && end > first && end - first <= code_size,
          "Adam source line table has the wrong code extent");
    for (uint64_t i = 0; i < lines; i++) {
      const auto addr = address(i);
      Check(!addr || (addr >= first && addr < end),
            "Adam source line points outside its function");
    }
  }

  void StartupDefine(const std::array<uint64_t, 11> &def)
  {
    String(def[3]);
    String(def[4]);
    const auto name = ReadGuestName(vm, def[1]);
    Check(startup_defines.insert(name).second,
          ("Duplicate startup define " + name).c_str());
    const auto list = std::find_if(std::begin(adam_startup_lists), std::end(adam_startup_lists),
                                   [&](const auto &item) { return item.name == name; });
    if (list != std::end(adam_startup_lists)) {
      Check(uint32_t(def[2]) == 4 && def[10] == list->count && !def[4] &&
                ReadGuestName(vm, def[3]) == "AD:0x0",
            ("Invalid Adam startup list " + name).c_str());
      Allocation(def[8], 1, list->data.size());
      Allocation(def[9], 1, list->count * sizeof(uint64_t));
      const auto literal = Read<1>(def[9])[0];
      Check(GuestBytesEqual(vm, def[8], list->data) &&
                GuestBytesEqual(vm, literal, list->data),
            "Adam startup list bytes differ");
      for (size_t i = 0, offset = 0; i < list->count; ++i) {
        Check(Read<1>(def[9] + i * sizeof(uint64_t))[0] == literal + offset,
              "Adam startup list offset differs");
        offset = list->data.find('\0', offset) + 1;
      }
      return;
    }

    String(def[8]);
    const auto idx = def[4] ? ReadGuestName(vm, def[4]) : std::string{};
    const auto link = ReadGuestName(vm, def[3]);
    const auto value = ReadGuestName(vm, def[8]);
    if (name == "ST_BIBLE_LINES") {
      Check(uint32_t(def[2]) == 4 && def[10] == UINT64_MAX && !def[9] &&
                !def[4] && link.starts_with("AD:0x") && value == "100110",
            "Invalid Bible line count");
      return;
    }
    Check((name == "INS_REG_PERSONAL_INITIALS" || name == "INS_REG_MACHINE_NUM") &&
              uint32_t(def[2]) == 0x01000004 && def[10] == UINT64_MAX && !def[9] &&
              idx == "Registry/Install Registration" &&
              link.starts_with("FL:~/Tmp.DD.Z,") &&
              value == (name == "INS_REG_MACHINE_NUM" ? "0" : "\"\""),
          ("Invalid startup registration define " + name).c_str());
  }

  void VerifyTable(uint64_t table, uint64_t parent, bool classes)
  {
    Allocation(table, 1, 32);
    const auto header = Read<4>(table);
    Check(header[0] == parent && header[1] == 1023 && !header[2],
          "Adam startup namespace inherited the wrong table");
    Allocation(header[3], 1, 1024 * 8);
    for (size_t i = 0; i < 1024; i += 64) {
      const auto buckets = Read<64>(header[3] + i * 8);
      for (auto address : buckets)
        while (address) {
          const auto entry = Read<3>(address);
          const auto type = uint32_t(entry[2]) & 0x1FFFF;
          if (type == 0x10 || type == 0x20) {
            Check(classes, "Adam source table unexpectedly owns a class");
            Allocation(address, 0, 5 * 128);
            const auto cls = Read<16>(address);
            String(cls[1]);
            String(cls[3]);
            String(cls[4]);
            String(cls[6]);
            Check(!cls[5] && !cls[7], "Unexpected Adam class relocation metadata");
            Members(cls[11], 0);
          } else if (type == 0x40) {
            Check(!classes, "Typed function in the wrong Adam table");
            FunctionRecord(address);
            const auto fun = Read<21>(address);
            String(fun[1]);
            String(fun[3]);
            String(fun[4]);
            String(fun[6]);
            Check(!fun[7] && !fun[20],
                  "Unexpected Adam function relocation metadata");
            Members(fun[11], 0);
            const auto name = ReadGuestName(vm, fun[1]);
            if (HomeStartUpName(name)) {
              Check((uint16_t(fun[10] >> 48) & FF__EXTERN) &&
                        !fun[5] && !fun[11] && !fun[17] && fun[16] &&
                        Read<1>(fun[16] + offsetof(CHashClass, size))[0] == 0 &&
                        home_functions.emplace(name, fun[19]).second,
                    "Invalid typed HomeSys startup hook");
            } else if (fun[3])
              SourceFunction(name, fun);
            else
              Check((uint16_t(fun[10] >> 48) & 0x2000) && fun[19] && !fun[5],
                    "Adam runtime header is unbound or has a source map");
          } else if (type == 8) {
            Check(!classes, "Typed global in the wrong Adam table");
            Allocation(address, 1, 136);
            const auto var = Read<17>(address);
            String(var[1]);
            String(var[3]);
            String(var[4]);
            String(var[6]);
            Check(!var[5] && !var[7] && (var[9] & 16),
                  "Adam runtime global is not a native alias");
            Dimensions(var[12]);
            if (var[11])
              Callback(var[11], 0);
          } else if (type == 4) {
            Allocation(address, 1, 88);
            const auto def = Read<11>(address);
            String(def[1]);
            Check(!def[5] && !def[6] && !def[7],
                  "Unexpected Adam define relocation metadata");
            if (classes) {
              String(def[8]);
              Check(!def[3] && !def[4] && !def[9] && def[10] == UINT64_MAX,
                    "Unexpected compiler namespace definition");
            } else
              StartupDefine(def);
          } else if (!classes && type == HTT_EXPORT_SYS_SYM) {
            Allocation(address, 1, sizeof(CHashExport));
            String(entry[1]);
            const auto name = ReadGuestName(vm, entry[1]);
            const auto symbol = Read<9>(address);
            Check(HomeStartUpName(name) && uint32_t(symbol[2]) ==
                      (HTT_EXPORT_SYS_SYM | HTF_IMM) &&
                      symbol[8] && symbol[8] < 0x96600 &&
                      home_exports.emplace(name, symbol[8]).second,
                  "Invalid native HomeSys startup export");
          } else {
            Check(classes && (type == 1 || type == 0x200),
                  "Unexpected Adam namespace entry type");
            Allocation(address, 1, type == 1 ? 72 : 48);
            String(entry[1]);
          }
          address = entry[0];
        }
    }
  }
};

static void VerifyCoverage(BlockRanges blocks, const BlockRanges &ranges)
{
  std::sort(blocks.begin(), blocks.end());
  auto block = blocks.begin();
  for (auto [start, end] : ranges) {
    while (start < end) {
      Check(block != blocks.end() && block->first == start && block->second <= end,
            "Block pool has a gap or overlap");
      start = block++->second;
    }
  }
  Check(block == blocks.end(), "Block pool has pages outside its ranges");
}

static void ReadCachedFreePages(CMonitor &vm, uint64_t pool,
                                BlockRanges &ranges)
{
  constexpr uint64_t page = 512, slots = 256;
  constexpr uint64_t hash = 0x28, hash2 = hash + slots * 8;
  std::set<uint64_t> seen;
  auto read = [&](uint64_t head, size_t slot, bool large) {
    for (auto addr = head; addr;) {
      Check(!(addr & (page - 1)) && seen.insert(addr).second,
            "Invalid cached free page link");
      auto block = ReadPhysical<3>(vm, addr);
      uint64_t pages = block[2] >> 32;
      Check(static_cast<uint32_t>(block[2]) == 0x6E55424D && pages &&
                (large ? pages >= slots &&
                             size_t(std::bit_width(pages - 2) - 1) == slot
                       : pages == slot),
            "Invalid cached free page block");
      ranges.emplace_back(addr, addr + pages * page);
      addr = block[0];
    }
  };
  for (size_t i = 0; i < slots; i += 64) {
    auto bucket = ReadPhysical<64>(vm, pool + hash + 8 * i);
    for (size_t j = 0; j < bucket.size(); j++)
      read(bucket[j], i + j, false);
  }
  auto large = ReadPhysical<55>(vm, pool + hash2);
  for (size_t i = 0; i < large.size(); i++)
    read(large[i], i, true);
}

static uint64_t VerifyGraphicsContexts(CMonitor &vm, uint64_t graphics,
                                       uint64_t owner, bool desktop)
{
  const auto contexts = ReadPhysical<8>(vm, graphics);
  auto z_buf = ReadPhysical<1>(vm, graphics + 72)[0];
  Check(z_buf >= 16 && ReadPhysical<2>(vm, z_buf - 16) ==
                           std::array<uint64_t, 2>{owner, 19 * 512 - 24},
        "Invalid startup window depth allocation");
  Check(ReadPhysical<1>(vm, graphics + 10480)[0] == 1,
        "Invalid initial graphics zoom");
  constexpr uint64_t flags[] = {0, 0x24000, 0x4000, 0x4000, 0, 0x4000};
  auto bitmap = ReadPhysical<1>(vm, graphics + 88)[0];
  Check(bitmap >= 16 && ReadPhysical<2>(vm, bitmap - 16) ==
                            std::array<uint64_t, 2>{owner, 17 * 512 - 24},
        "Invalid startup window coverage allocation");
  const std::array<uint64_t, 4> depth{
      ReadPhysical<1>(vm, z_buf)[0],
      ReadPhysical<1>(vm, z_buf + (2 * 80 + 1) * 2, 'h')[0],
      ReadPhysical<1>(vm, z_buf + (2 * 80 + 41) * 2, 'h')[0],
      ReadPhysical<1>(vm, z_buf + 9592)[0]};
  // The tiled terminals cover Adam at depth 2 after desktop startup.
  const auto expected_depth =
      desktop ? std::array<uint64_t, 4>{0x0001000100010001, 4, 3,
                                        0x0003000300030003}
              : std::array<uint64_t, 4>{};
  auto coverage = ReadPhysical<1>(vm, bitmap)[0];
  auto highest = ReadPhysical<1>(vm, graphics + 96)[0];
  if (depth != expected_depth || coverage != (desktop ? 0x1A : 0) ||
      highest != (desktop ? 4u : 0u)) {
    std::ostringstream message;
    message << "Invalid startup window depth or coverage ("
            << (desktop ? "desktop" : "compiler unavailable") << ", depth"
            << std::hex << std::uppercase;
    for (auto value : depth)
      message << ' ' << value;
    message << ", coverage " << coverage << ", highest " << highest << ')';
    throw std::runtime_error(message.str());
  }
  uint64_t used = (19 + 17) * 512 - 48;
  const auto sprite_hash = ReadPhysical<1>(vm, graphics + 80)[0];
  used += VerifyCompilerAllocation(vm, sprite_hash, owner, sizeof(CHashTable));
  const auto sprite_table = ReadPhysical<4>(vm, sprite_hash);
  Check(!sprite_table[0] && sprite_table[1] == 511, "Invalid sprite code hash table");
  used += VerifyCompilerAllocation(vm, sprite_table[3], owner, 512 * sizeof(uint64_t));
  uint32_t sprite_types = 0;
  for (auto bucket : ReadPhysical<512>(vm, sprite_table[3])) {
    for (auto entry = bucket; entry;) {
      used += VerifyCompilerAllocation(vm, entry, owner, sizeof(CHashGeneric));
      const auto code = ReadPhysical<6>(vm, entry);
      Check(uint32_t(code[2]) == 1 && code[3] < 30 &&
                !(sprite_types & (uint32_t{1} << code[3])),
            "Invalid sprite code hash entry");
      sprite_types |= uint32_t{1} << code[3];
      used += VerifyCompilerAllocation(vm, code[1], owner,
                                       ReadGuestName(vm, code[1]).size() + 1);
      entry = code[0];
    }
  }
  Check(sprite_types == (uint32_t{1} << 30) - 1, "Missing sprite code hash entries");
  for (size_t i=0;i<2;i++)
    used+=VerifyCompilerAllocation(vm,contexts[i],owner,256*sizeof(uint64_t));
  Check(contexts[0]!=contexts[1] &&
            ReadPhysical<1>(vm,contexts[0]+0x81*8)[0]==0xFF000000000000FFULL &&
            ReadPhysical<1>(vm,contexts[1]+0x81*8)[0]==0x8181818181818181ULL,
        "Invalid glyph mask or color table");
  auto text_base = ReadPhysical<1>(vm, graphics + 64)[0];
  auto vga_text_cache = ReadPhysical<1>(vm, graphics + 104)[0];
  Check(text_base >= 16 && vga_text_cache >= 16 &&
            ReadPhysical<2>(vm, text_base - 16) ==
                std::array<uint64_t, 2>{owner, 38 * 512 - 24} &&
            ReadPhysical<2>(vm, vga_text_cache - 16) ==
                std::array<uint64_t, 2>{owner, 19 * 512 - 24},
        "Invalid graphics text layer");
  used += (38 + 19) * 512 - 48;
  const auto tables = ReadPhysical<9>(vm, graphics + 10408);
  Check(!tables[0], "Unexpected zoom level zero");
  for (size_t zoom = 1; zoom < tables.size(); zoom++) {
    uint64_t size = 256 * zoom + 16;
    if (size >= 1024)
      size = CeilDiv(size + 24, 512) * 512 - 24;
    Check(tables[zoom] >= 16 &&
              ReadPhysical<2>(vm, tables[zoom] - 16) ==
                  std::array<uint64_t, 2>{owner, size} &&
              (ReadPhysical<1>(vm, tables[zoom])[0] & 0xFFFF) ==
                  (((1ULL << zoom) - 1) << 8),
          "Invalid screen zoom table");
    used += size;
  }
  for (size_t i = 0; i < std::size(flags); ++i) {
    uint64_t dc = contexts[i + 2];
    Check(dc >= 16 && std::count(contexts.begin(), contexts.end(), dc) == 1,
          "Missing or duplicate graphics device context");
    Check(ReadPhysical<4>(vm, dc) ==
              std::array<uint64_t, 4>{0, 0, (640ULL << 32) | 640,
                                      (flags[i] << 32) | 480},
          "Invalid graphics device context geometry");
    auto matrix = ReadPhysical<1>(vm, dc + 200)[0];
    auto body = ReadPhysical<1>(vm, dc + 384)[0];
    Check(matrix >= 16 && body >= 16, "Missing graphics buffer");
    auto context_alloc = ReadPhysical<2>(vm, dc - 16);
    auto matrix_alloc = ReadPhysical<2>(vm, matrix - 16);
    auto body_alloc = ReadPhysical<2>(vm, body - 16);
    Check(context_alloc == std::array<uint64_t, 2>{owner, 424} &&
              matrix_alloc == std::array<uint64_t, 2>{owner, 144} &&
              body_alloc == std::array<uint64_t, 2>{owner, 1026 * 512 - 24},
          "Invalid graphics device context allocations");
    auto first = ReadPhysical<1>(vm, body)[0];
    auto last = ReadPhysical<1>(vm, body + 640 * 480 - 8)[0];
    Check(ReadPhysical<1>(vm, matrix)[0] == 1ULL << 32,
          "Invalid graphics device context matrix");
    if (i == 1)
      Check(first == UINT64_MAX && last == UINT64_MAX,
            "The drawing layer did not start transparent");
    else if (i == 3 || i == 4)
      Check(!((first | last) & 0xF0F0F0F0F0F0F0F0ULL),
            "The composed frame contains values outside the VGA palette");
    else if (i == 5)
      Check(!first && !last, "The unused zoom buffer did not start empty");
    used += context_alloc[1] + matrix_alloc[1] + body_alloc[1];
  }
  // Each diameter has four pen contexts with their own matrices and bodies.
  for (uint64_t diameter = 0; diameter < 64; diameter++) {
    const auto stride = (diameter + 7) & ~7ULL;
    uint64_t body = stride * diameter + 16;
    if (body >= 1024)
      body = CeilDiv(body + 24, 512) * 512 - 24;
    used += 4 * (424 + 144 + body);
  }
  return used;
}

static uint64_t VerifyDiskCache(CMonitor &vm, uint64_t disk, uint64_t owner,
                                uint64_t pool_bytes, const BlockRanges &ranges)
{
  constexpr uint64_t scale_limit = 2ULL * 1024 * 1024 * 1024,
                     block_size = 512, cache_record = 560, cache_header = 48,
                     buckets = 0x2000;
  const uint64_t request =
      pool_bytes >= scale_limit
          ? 0x40000
          : 2048 + (0x40000 - 2048) * pool_bytes / scale_limit;
  const auto cache = ReadPhysical<4>(vm, disk + 40);
  if (request < 0x2000) {
    Check(cache == std::array<uint64_t, 4>{},
          "Unexpected disk cache allocation below the initialization threshold");
    return 0;
  }
  const std::array<uint64_t, 3> sizes{
      CompilerAllocationSize(request), CompilerAllocationSize(cache_header),
      CompilerAllocationSize(buckets * 2 * 8)};
  BlockRanges allocations;
  for (size_t i = 0; i < sizes.size(); ++i) {
    const uint64_t ptr = cache[i], size = sizes[i];
    Check(ptr >= 16 && !(ptr & 7) &&
              std::any_of(ranges.begin(), ranges.end(), [&](const auto &range) {
                return ptr - 16 >= range.first && ptr - 16 <= range.second &&
                       size <= range.second - (ptr - 16);
              }) &&
              ReadPhysical<2>(vm, ptr - 16) ==
                  std::array<uint64_t, 2>{owner, size},
          "Invalid boot disk cache allocation or owner");
    allocations.emplace_back(ptr - 16, ptr - 16 + size);
  }
  std::sort(allocations.begin(), allocations.end());
  Check(allocations[0].second <= allocations[1].first &&
            allocations[1].second <= allocations[2].first,
        "Overlapping boot disk cache allocations");
  const uint64_t count = (sizes[0] - 16) / cache_record;
  Check(count && cache[3] == count * block_size,
        "Invalid boot disk cache capacity");
  auto valid_entry = [&](uint64_t ptr) {
    return ptr >= cache[0] && ptr - cache[0] < count * cache_record &&
           (ptr - cache[0]) % cache_record == 0;
  };
  const auto links = ReadPhysical<2>(vm, cache[1]);
  Check(valid_entry(links[0]) && valid_entry(links[1]) &&
            ReadPhysical<1>(vm, links[0] + 8)[0] == cache[1] &&
            ReadPhysical<1>(vm, links[1])[0] == cache[1],
        "Invalid boot disk cache LRU sentinel");
  const uint64_t used = sizes[0] + sizes[1] + sizes[2];
  std::cout << "Verified disk cache " << cache[3] << " bytes, heap bytes "
            << used << '\n';
  return used;
}

static uint64_t VerifyDriveSectorCaches(CMonitor &vm, uint64_t disk,
                                         uint64_t owner,
                                         const BlockRanges &ranges)
{
  constexpr uint64_t drive_count = 26, drive_size = 160, sector_size = 512;
  const auto drives = ReadPhysical<1>(vm, disk + 88)[0];
  const auto boot_drive = ReadPhysical<1>(vm, 0x100368)[0];
  auto allocation = [&](uint64_t ptr, uint64_t bytes) {
    const auto size = CompilerAllocationSize(bytes);
    Check(ptr >= 16 && !(ptr & 7) &&
              std::any_of(ranges.begin(), ranges.end(), [&](const auto &range) {
                return ptr - 16 >= range.first && ptr - 16 <= range.second &&
                       size <= range.second - (ptr - 16);
              }) &&
              ReadPhysical<2>(vm, ptr - 16) ==
                  std::array<uint64_t, 2>{owner, size},
          "Invalid boot drive or FAT sector cache allocation");
    return size;
  };
  allocation(drives, drive_count * drive_size);
  uint64_t used = 0, mounted = 0;
  for (uint64_t i = 0; i < drive_count; ++i) {
    const auto addr = drives + i * drive_size;
    const auto drv = ReadPhysical<18>(vm, addr);
    if (uint32_t(drv[1]) != 0x56535644) {
      Check(!drv[17], "Unmounted drive retains a FAT sector allocation");
      continue;
    }
    // The fixed-area boot tests have no attached writable IDE disk.
    Check(addr == boot_drive && (drv[1] >> 48) == 1 &&
              drv[6] == drv[7] && drv[6] > drv[2] &&
              drv[9] >= drv[6] && !drv[15] &&
              drv[16] <= drv[9] - drv[6],
          "Unexpected mounted drive or dirty boot FAT sector cache");
    used += allocation(drv[17], sector_size);
    ++mounted;
  }
  Check(mounted == (boot_drive ? 1u : 0u),
        "Missing boot drive FAT sector cache");
  std::cout << "Verified mounted drive sector caches " << mounted
            << ", heap bytes " << used << '\n';
  return used;
}

#include "TestBootDocs.hpp"

static uint64_t VerifyKeyDevHeap(CMonitor &vm, uint64_t head, uint64_t owner,
                                  bool compiler_initialized, bool desktop)
{
  const auto fields = ReadPhysical<11>(vm, head);
  const auto callbacks = fields[6], normal = fields[9], shifted = fields[10];
  uint64_t used = 0;
  for (auto table : {callbacks, normal, shifted})
    used += VerifyCompilerAllocation(vm, table, owner, 26 * sizeof(uint64_t));

  constexpr uint64_t irq_flags =
      (1U << ('C' - 'A')) | (1U << ('D' - 'A')) | (1U << ('N' - 'A')) |
      (1U << ('V' - 'A')) | (1U << ('X' - 'A'));
  Check(fields[7] == irq_flags, "Invalid Ctrl-Alt interrupt flags");
  auto handlers = ReadPhysical<26>(vm, callbacks);
  auto no_shift = ReadPhysical<26>(vm, normal);
  auto with_shift = ReadPhysical<26>(vm, shifted);
  for (unsigned i = 0; i < 26; ++i) {
    std::string_view desc, shift_desc;
    switch ('A' + i) {
    case 'A':
      if (desktop)
        desc = "Cmd /Extended ASCII";
      break;
    case 'B':
      if (desktop)
        desc = "Cmd /Bible";
      break;
    case 'C': desc = "Cmd /Break Execution"; break;
    case 'D': desc = "Cmd /Enter Debugger"; break;
    case 'F': desc = "Cmd /Toggle Aux Font"; break;
    case 'G':
      if (desktop) {
        desc = "Cmd /Grid On";
        shift_desc = "Cmd /Grid Off";
      }
      break;
    case 'M': desc = "Cmd /Toggle Mute"; break;
    case 'N': desc = "Cmd /Next Focus Task"; break;
    case 'S':
      if (compiler_initialized)
        desc = "Cmd /Scrn Shot to Clip";
      break;
    case 'T': desc = "Cmd /Terminal Window"; break;
    case 'V': desc = "Cmd /VGA Flush"; break;
    case 'X': desc = "Cmd /Kill Focused Task"; break;
    case 'Z':
      if (compiler_initialized) {
        desc = "Cmd /Zoom In";
        shift_desc = "Cmd /Zoom Out";
      }
      break;
    }
    Check(bool(handlers[i]) == !desc.empty(), "Unexpected Ctrl-Alt callback");
    for (const auto &[address, expected] :
         {std::pair{no_shift[i], desc}, std::pair{with_shift[i], shift_desc}}) {
      Check(bool(address) == !expected.empty(), "Unexpected Ctrl-Alt description");
      if (address) {
        Check(ReadGuestName(vm, address) == expected, "Wrong Ctrl-Alt description");
        used += VerifyCompilerAllocation(vm, address, owner, expected.size() + 1);
      }
    }
  }

  const size_t count = compiler_initialized ? 3 : 2;
  constexpr uint64_t priorities[]{0x40000000, 0x60000000, 0x80000000};
  uint64_t entry = fields[0], last = head;
  for (size_t i = 0; i < count; ++i) {
    Check(entry != head, "Missing key device entry");
    used += VerifyCompilerAllocation(vm, entry, owner, sizeof(CKeyDevEntry));
    auto record = ReadPhysical<6>(vm, entry);
    Check(record[1] == last && record[2] == priorities[i] &&
              record[3] == (i == 2 ? KDF_HAS_DESCS : 0) &&
              record[4] && record[5],
          "Invalid key device entry");
    last = entry;
    entry = record[0];
  }
  Check(entry == head && fields[1] == last, "Invalid key device list");
  return used;
}

static uint64_t VerifyGodVocabulary(CMonitor &vm, uint64_t god,
                                    uint64_t owner, bool desktop)
{
  const auto state = ReadPhysical<4>(vm, god);
  if (!desktop) {
    Check(state == std::array<uint64_t, 4>{},
          "God vocabulary initialized before Adam startup");
    return 0;
  }
  constexpr char mask[] = "/Adam/God/Vocab.DD*";
  Check(state[2] == 0x281801 && GuestBytesEqual(vm, state[1], {mask, sizeof(mask)}),
        "Invalid startup God vocabulary mask or flags");
  uint64_t used = VerifyCompilerAllocation(vm, state[1], owner, sizeof(mask));
  used += VerifyCompilerAllocation(vm, state[0], owner, state[3] * 8);
  if (!state[3])
    return used;

  const auto bytes = FileRead("Adam/God/Vocab.DD");
  uint64_t count = 0;
  size_t length = 0;
  for (uint8_t ch : bytes) {
    if (ch >= 128 || ch == '\'' || ch == '_' ||
        ('0' <= ch && ch <= '9') || ('A' <= ch && ch <= 'Z') ||
        ('a' <= ch && ch <= 'z')) {
      length++;
    } else if (length) {
      used += CompilerAllocationSize(length + 1);
      count++;
      length = 0;
    }
  }
  if (length) {
    used += CompilerAllocationSize(length + 1);
    count++;
  }
  Check(state[3] == count, "Invalid startup God vocabulary word count");
  return used;
}

static uint64_t VerifyBootstrapTSS(CMonitor &vm, uint64_t owner)
{
  constexpr uint64_t boot_cpu = SYS_FIXED_AREA + 0x200;
  auto tss = ReadPhysical<1>(vm, boot_cpu + offsetof(CCPU, tss))[0];
  uint64_t used = VerifyCompilerAllocation(vm, tss, owner, sizeof(CTSS));
  Check(ReadPhysical<1>(vm, tss + offsetof(CTSS, io_map_offset), 'h')[0] ==
                offsetof(CTSS, io_map) &&
            ReadPhysical<1>(vm, tss + offsetof(CTSS, io_map), 'b')[0] == 0xFF &&
            ReadPhysical<1>(vm, tss + offsetof(CTSS, st0) - 1, 'b')[0] == 0xFF &&
            ReadPhysical<2>(vm, tss + offsetof(CTSS, tr), 'h') ==
                std::array<uint64_t, 2>{0x80, 0x880},
        "Invalid bootstrap task-state segment");
  const auto stacks = ReadPhysical<3>(vm, tss + offsetof(CTSS, st0));
  const auto tops = ReadPhysical<3>(vm, tss + offsetof(CTSS, rsp0));
  Check(stacks[0] != stacks[1] && stacks[0] != stacks[2] &&
            stacks[1] != stacks[2],
        "Bootstrap interrupt stacks share an allocation");
  for (size_t i = 0; i < stacks.size(); ++i) {
    auto actual = VerifyCompilerAllocation(vm, stacks[i], owner, MEM_DFT_STK);
    Check(tops[i] == stacks[i] + actual - sizeof(CMemUsed),
          "Invalid bootstrap interrupt stack top");
    used += actual;
  }
  return used;
}

static void VerifyPools(CMonitor &vm, const fs::path &dir,
                        uint64_t heap, uint64_t ram_end,
                        const std::string &output, uint64_t range_bytes,
                        uint64_t symbol_used, uint64_t key_device_used,
                        const std::vector<CTestE820> &e820, uint64_t idle,
                        uint64_t graphics, uint64_t disk, uint64_t winmgr, uint64_t left,
                        uint64_t right, uint64_t god, bool desktop,
                        const CCompilerState &compiler,
                        std::span<const CNativeSourceMap> maps)
{
  constexpr uint64_t adam = 0x100300, adam_hc = 0x101188, code_pool = 0x1007A8;
  constexpr uint64_t code_base = 0x1000000, page = 512;
  auto high_e801 = ReadPhysical<1>(vm, 0x7C42, 'h')[0];
  uint64_t bios = ram_end + (high_e801 << 16), usable = 0;
  for (auto entry : e820)
    if (entry.type == 1)
      usable += entry.size;
  uint64_t total = std::max(bios, usable);
  uint64_t limit = total > 0x100000000  ? 0x80000000
                   : total > 0x80000000 ? total / 4
                                        : total;
  uint64_t pool = 0, data_bytes = 0;
  BlockRanges data_ranges;
  if (limit < total) {
    for (auto entry : e820) {
      if (entry.type != 1)
        continue;
      uint64_t base = std::max(entry.base, limit),
               end = entry.base + entry.size;
      if (base >= end)
        continue;
      data_bytes += end - base;
      if (!pool) {
        pool = base;
        base = (base + 0x9E0 + page - 1) & ~(page - 1);
      }
      data_ranges.emplace_back(base, end);
    }
  }

  const uint64_t expected_data_hc = pool ? limit - 3 * page + 0x28 : adam_hc;
  auto adam_heaps = ReadPhysical<2>(vm, adam + 0x20);
  Check(adam_heaps == std::array<uint64_t, 2>{adam_hc, expected_data_hc},
        "Invalid Adam heap selection");
  const uint64_t srv = adam + 0x3D8;
  const auto queues = ReadPhysical<4>(vm, srv);
  uint64_t initial_message_used = 0;
  if (desktop) {
    constexpr uint64_t idle_and_awaiting = (1 << 3) | (1 << 9);
    Check(queues == std::array<uint64_t, 4>{srv, srv, srv + 16, srv + 16} &&
              (ReadPhysical<1>(vm, adam + 0x18)[0] & idle_and_awaiting) ==
                  idle_and_awaiting,
          "Adam did not flush its startup message and wait for jobs");
  } else {
    Check(queues[0] > 16 && queues[0] != srv && queues[0] == queues[1],
          "Missing the initial mouse position message");
    auto initial = ReadPhysical<14>(vm, queues[0]);
    const auto left = ReadPhysical<1>(vm, adam + offsetof(CTask, pix_left))[0];
    const auto top = ReadPhysical<1>(vm, adam + offsetof(CTask, pix_top))[0];
    const auto [scroll_x, scroll_y] =
        ReadPhysical<2>(vm, adam + offsetof(CTask, scroll_x));
    Check(initial[0] == srv && initial[1] == srv && initial[2] == srv &&
              initial[3] == 1 && initial[5] == MSG_MS_MOVE &&
              initial[9] == GR_WIDTH / 2 - left - scroll_x &&
              initial[10] == GR_HEIGHT / 2 - top - scroll_y && !initial[13],
          "Invalid initial mouse position message");
    auto allocation = ReadPhysical<2>(vm, queues[0] - 16);
    Check(allocation[0] == expected_data_hc && allocation[1] == 0x80,
          "Invalid mouse message allocation");
    initial_message_used = allocation[1];
  }
  uint64_t graphics_used = 0;
  if (desktop) {
    graphics_used = VerifyGraphicsContexts(vm, graphics, expected_data_hc, true);
    const auto head = winmgr + offsetof(CTask, next_ctrl);
    const auto links = ReadPhysical<2>(vm, head);
    Check(links[0] != head && links[0] == links[1],
          "Missing the wallpaper terminal control");
    graphics_used += VerifyCompilerAllocation(vm, links[0], expected_data_hc, sizeof(CCtrl));
    graphics_used += CompilerAllocationSize(1184);
    const auto ctrl = ReadPhysical<20>(vm, links[0]);
    Check(ctrl[0] == head && ctrl[1] == head && ctrl[2] == winmgr &&
              ctrl[3] == CTRLT_GENERIC && ctrl[4] == CTRLF_SHOW &&
              ctrl[5] < ctrl[6] && ctrl[6] == GR_WIDTH - 1 &&
              ctrl[7] < ctrl[8] && ctrl[8] == GR_HEIGHT - 1 &&
              ctrl[15] && ctrl[17],
          "Invalid wallpaper terminal control");
  } else {
    Check(ReadPhysical<14>(vm, graphics) == std::array<uint64_t, 14>{} &&
              ReadPhysical<10>(vm, graphics + 10408) == std::array<uint64_t, 10>{},
          "Compiler failure allocated Adam graphics state");
  }
  // The dictionary retains REP_OUTSB's empty 16-byte instruction entry.
  // OpCodes.DD supplies 924 non-alias entries, including 909 in the 64-bit table.
  const uint64_t asm_hash_used = compiler.initialized ? 0x10528 +
      CompilerAllocationSize(924 * 8) + CompilerAllocationSize(909 * 8) : 0;
  std::smatch raw_screen;
  Check(std::regex_search(output,raw_screen,
                         std::regex(R"(raw screen (0x[0-9a-f]+))")),
        "Missing raw screen image");
  const uint64_t raw=std::stoull(raw_screen[1].str(),nullptr,16);
  constexpr uint64_t raw_used=76*page-24;
  Check(raw && ReadPhysical<2>(vm,raw-16)==
                   std::array<uint64_t,2>{expected_data_hc,raw_used},
        "Invalid raw screen image allocation");
  // Five 32-byte FIFO records, two 8-byte packet buffers, two 4 KiB
  // byte buffers, and one 32 KiB scan-code buffer, including heap headers.
  constexpr uint64_t fifo_used = 5 * (32 + 16) + 2 * (8 + 16) +
                                 2 * (9 * page - 24) + 65 * page - 24;
  auto code = VerifyHeap(vm, adam_hc, code_pool, adam);
  auto data = pool ? VerifyHeap(vm, expected_data_hc, pool, adam) : CTestHeap{};
  const auto adam_table = ReadPhysical<1>(vm, adam + 0x3D0)[0];
  const auto kernel_table = ram_end - 0x248;
  std::array<uint64_t, 2> source_used{};
  if (desktop) {
    const auto classes = ReadPhysical<1>(vm, adam_table)[0];
    Check(adam_table != kernel_table && classes != kernel_table &&
              classes != adam_table, "Missing Adam startup namespaces");
    VerifyAdamClassRecords(vm, classes, adam_hc, expected_data_hc, code,
                           pool ? data : code, kernel_table);
    CAdamSourceAllocations graph(vm, dir, adam_hc, expected_data_hc,
                                 code, pool ? data : code);
    source_used = graph.Verify(adam_table, classes, kernel_table, maps);
  } else
    Check(adam_table == kernel_table, "Compiler failure published Adam sources");
  const uint64_t code_bytes = ram_end - heap + limit - code_base;
  const uint64_t cache_used =
      VerifyDiskCache(vm, disk, expected_data_hc, pool ? data_bytes : code_bytes,
                      pool ? data.ranges : code.ranges);
  const uint64_t sector_cache_used =
      VerifyDriveSectorCaches(vm, disk, expected_data_hc,
                              pool ? data.ranges : code.ranges);
  const uint64_t registry_used =
      desktop ? VerifyRegistryHeap(vm, expected_data_hc, adam) : 0;
  const uint64_t clipboard_used =
      desktop ? VerifyClipboardHeap(vm, expected_data_hc, adam) : 0;
  const uint64_t terminal_used =
      desktop ? VerifyAdamTerminalHeap(vm, expected_data_hc, adam) : 0;
  // The two God FIFOs each use a 32-byte record and a 16 KiB buffer.
  const uint64_t god_fifo_used = desktop ? 2 * (32 + 16 + 33 * page - 24) : 0;
  const uint64_t god_vocab_used =
      VerifyGodVocabulary(vm, god, expected_data_hc, desktop);
  // Changing directories during vocabulary loading can move the boot
  // directory string from Adam's code heap to its separate data heap.
  const auto directory = ReadPhysical<1>(vm, adam + 0x70)[0];
  const auto directory_header = ReadPhysical<2>(vm, directory - 16);
  const uint64_t directory_data_used =
      pool && directory_header[0] == expected_data_hc ? directory_header[1] : 0;
  const uint64_t tss_used = VerifyBootstrapTSS(vm, expected_data_hc);
  const uint64_t boot_used = range_bytes + late_used + symbol_used +
                             drive_used + initial_message_used + graphics_used +
                             asm_hash_used + raw_used + fifo_used + key_device_used +
                             compiler.data_used + cache_used + sector_cache_used +
                             source_used[1] + registry_used + clipboard_used + terminal_used +
                             god_fifo_used +
                             god_vocab_used + directory_data_used + tss_used;
  // Default registration executes four statements with inline string data.
  // The compiler retains the StrCpy, two HashPublic, and Print allocations.
  const uint64_t registry_code_used = desktop ? 64 + 88 + 88 + 96 : 0;
  uint64_t code_used = 0x42840 + fault_used + compiler.code_used + source_used[0] +
                       registry_code_used + (pool ? 0x5E8 : boot_used) -
                       directory_data_used;
  uint64_t data_used = boot_used, data_alloced = 0;
  BlockRanges data_used_ranges;
  for (auto task : {idle, winmgr, left, right}) {
    if (!task)
      continue;
    auto heaps = ReadPhysical<2>(vm, task + 0x20);
    auto task_allocation = ReadPhysical<2>(vm, task - 16);
    auto code_hc = ReadPhysical<2>(vm, heaps[0] - 16);
    Check(task_allocation == std::array<uint64_t, 2>{adam_hc, 3 * page - 24} &&
              code_hc[0] == expected_data_hc &&
              (heaps[0] != heaps[1]) == bool(pool),
          "Startup task or heap has the wrong owner");
    auto task_code = VerifyHeap(vm, heaps[0], code_pool, task);
    const auto task_table = ReadPhysical<1>(vm, task + 0x3D0)[0];
    const auto task_header = ReadPhysical<4>(vm, task_table);
    VerifyCompilerAllocation(vm, task_table, heaps[1], 32);
    VerifyCompilerAllocation(vm, task_header[3], heaps[1], 1024 * 8);
    Check(task_header[0] == adam_table && task_header[1] == 1023 &&
              !task_header[2], "Startup task did not inherit Adam's namespace");
    code_used += task_allocation[1];
    code.alloced += task_code.alloced;
    code.ranges.insert(code.ranges.end(), task_code.ranges.begin(),
                       task_code.ranges.end());
    if (pool) {
      auto data_hc = ReadPhysical<2>(vm, heaps[1] - 16);
      auto task_data = VerifyHeap(vm, heaps[1], pool, task);
      Check(data_hc[0] == expected_data_hc &&
                task_data.alloced > 256 * 1024,
            "Invalid startup task data heap usage");
      Check(!task_code.used && !task_code.alloced,
            "Startup task allocated duplicate compiler class records");
      data_used += code_hc[1] + data_hc[1];
      data_alloced += task_data.alloced;
      data_used_ranges.insert(data_used_ranges.end(), task_data.ranges.begin(),
                              task_data.ranges.end());
    } else {
      Check(task_code.alloced > 256 * 1024,
            "A startup task stack is missing from the code heap");
      code_used += code_hc[1];
    }
  }
  if (code.used != code_used)
    throw std::runtime_error("Adam code heap used " + std::to_string(code.used) +
                             " bytes, expected " + std::to_string(code_used));
  Check(ReadPhysical<4>(vm, code_pool) ==
            std::array<uint64_t, 4>{0, code_bytes, code.alloced, code_base},
        "Invalid code block pool");
  auto high_free = ReadPhysical<3>(vm, code_base);
  auto low_free = ReadPhysical<3>(vm, heap);
  Check(high_free[0] == heap && !low_free[0] &&
            static_cast<uint32_t>(high_free[2]) == 0x6E55424D &&
            static_cast<uint32_t>(low_free[2]) == 0x6E55424D,
        "Invalid code pool free list");
  code.ranges.emplace_back(heap, heap + (low_free[2] >> 32) * page);
  code.ranges.emplace_back(code_base, code_base + (high_free[2] >> 32) * page);
  ReadCachedFreePages(vm, code_pool, code.ranges);
  VerifyCoverage(std::move(code.ranges), {{heap, ram_end}, {code_base, limit}});

  if (pool) {
    Check(data.used == data_used, "Invalid Adam data heap usage");
    data.ranges.insert(data.ranges.end(), data_used_ranges.begin(),
                       data_used_ranges.end());
    uint64_t prev = 0;
    for (auto [base, end] : data_ranges) {
      auto block = ReadPhysical<3>(vm, base);
      uint64_t free_end = base + (block[2] >> 32) * page;
      Check(block[0] == prev && static_cast<uint32_t>(block[2]) == 0x6E55424D &&
                free_end <= end,
            "Invalid data pool free list");
      prev = base;
      data.ranges.emplace_back(base, free_end);
    }
    Check(ReadPhysical<4>(vm, pool) ==
              std::array<uint64_t, 4>{
                  0, data_bytes, data.alloced + data_alloced, prev},
          "Invalid data block pool");
    ReadCachedFreePages(vm, pool, data.ranges);
    VerifyCoverage(std::move(data.ranges), data_ranges);
  }

  const std::regex pools(
      R"(heap limit (0x[0-9a-f]+), data pool (0x[0-9a-f]+))");
  std::smatch match;
  Check(std::regex_search(output, match, pools) &&
            std::stoull(match[1].str(), nullptr, 16) == limit - 1 &&
            std::stoull(match[2].str(), nullptr, 16) == pool,
        "Incorrect heap limit or data pool");
}

static void VerifyFixedArea(CMonitor &vm, const CBootMedia &media,
                            const fs::path &dir, uint64_t heap,
                            const std::string &registers,
                            const std::string &output, bool desktop,
                            const CCompilerState &compiler)
{
  constexpr uint64_t fixed = 0x100000, boot_cpu = fixed + 0x200,
                     adam = fixed + 0x300;
  uint64_t e801 = ReadPhysical<1>(vm, 0x7C40, 'h')[0];
  uint64_t ram_end = fixed + e801 * 1024;
  Check(heap < ram_end, "Code pool starts beyond E801 RAM");
  uint64_t top = ram_end - 0x4400;
  const auto e820 = ReadE820(vm);
  uint64_t range_bytes = VerifyDeviceRanges(vm, output, e820);
  uint64_t owner = ReadPhysical<1>(vm, adam + 0x28)[0];
  uint64_t graphics = 0, winmgr_slot = 0, disk = 0, key_device = 0, god = 0;
  std::vector<CNativeSourceMap> maps;
  uint64_t symbol_used =
      VerifyKernelSymbols(vm, top + 0x28, owner, graphics, winmgr_slot,
                          disk, key_device, god, compiler, desktop,
                          desktop ? media.native_maps : std::array<bool, 2>{},
                          maps);
  const uint64_t key_device_used =
      VerifyKeyDevHeap(vm, key_device, owner, compiler.initialized, desktop);
  uint64_t winmgr = ReadPhysical<1>(vm, winmgr_slot)[0];
  uint64_t left = 0, right = 0;
  if (desktop) {
    Check(winmgr && winmgr != adam, "Missing window manager task");
    left = ReadPhysical<1>(vm, winmgr + 0x88)[0];
    right = ReadPhysical<1>(vm, adam + 0x80)[0];
    Check(ReadPhysical<1>(vm, winmgr)[0] == winmgr &&
              ReadPhysical<3>(vm, winmgr + 0x78) ==
                  std::array<uint64_t, 3>{adam, adam, left} &&
              ReadPhysical<1>(vm, adam + 0x88)[0] == winmgr &&
              ReadPhysical<1>(vm, winmgr + 0x1B8)[0] > 0,
          "Broken window manager task queue");
    Check(left && right && left != right &&
              ReadPhysical<3>(vm, left + 0x78) ==
                  std::array<uint64_t, 3>{adam, winmgr, right} &&
              ReadPhysical<3>(vm, right + 0x78) ==
                  std::array<uint64_t, 3>{adam, left, adam},
          "Invalid startup terminal task queue");
    for (auto task : {left, right}) {
      auto docs = ReadPhysical<3>(vm, task + 0x30);
      Check(ReadPhysical<1>(vm, task)[0] == task &&
                (ReadPhysical<1>(vm, task + 0x18, 'w')[0] & 0x218) == 0x218 &&
                docs[0] && docs[0] == docs[1] && docs[2] && docs[2] != docs[0],
            "Missing startup terminal prompt or documents");
    }
  } else {
    Check(!winmgr && ReadPhysical<3>(vm, adam + 0x78) ==
                        std::array<uint64_t, 3>{0, adam, adam} &&
              ReadPhysical<3>(vm, adam + 0x30) == std::array<uint64_t, 3>{},
          "Compiler failure started Adam graphics or terminal tasks");
  }
  Check(ReadPhysical<1>(vm, fixed, 'h')[0] == 0x37F,
        "Missing initial FPU image");
  auto cpu = ReadPhysical<14>(vm, boot_cpu);
  Check(cpu[0] == boot_cpu && !cpu[1] && cpu[7] == adam &&
            cpu[8] && cpu[8] != adam &&
            cpu[12] == boot_cpu + 0x60 && cpu[13] == cpu[12],
        "Invalid bootstrap CPU record");
  // WinCalcIdles replaces the bootstrap value while the desktop is running.
  const auto idle_factor = std::bit_cast<double>(cpu[5]);
  Check(desktop ? 0.01 <= idle_factor && idle_factor <= 0.99
                : cpu[5] == 0x3F847AE147AE147C,
        "Invalid bootstrap CPU idle factor");
  uint64_t idle = cpu[8];
  auto idle_task = ReadPhysical<4>(vm, idle);
  Check(idle_task[0] == idle && static_cast<uint32_t>(idle_task[1]) == 0x536B7354 &&
            static_cast<uint32_t>(idle_task[3]) == 8 &&
            ReadPhysical<3>(vm, idle + 0x78) == std::array<uint64_t, 3>{adam, idle, idle} &&
            ReadPhysical<1>(vm, idle + 0x1A8)[0] == boot_cpu,
        "Invalid idle task record");
  VerifyPools(vm, dir, heap, ram_end, output, range_bytes, symbol_used,
              key_device_used, e820, idle, graphics, disk, winmgr, left, right,
              god, desktop, compiler, maps);

  constexpr uint64_t task_alloced = 0x44800;
  uint64_t used_block = ram_end - task_alloced;
  uint64_t stk = used_block + 0x28;
  const auto task_header = ReadPhysical<2>(vm, adam);
  const auto inhibit = desktop ? WIG_TASK_DFT-WIF_SELF_BORDER-
                                     WIF_SELF_GRAB_SCROLL-WIF_SELF_CTRLS
                               : WIG_TASK_DFT;
  Check(task_header[0] == adam && uint32_t(task_header[1]) == TASK_SIGNATURE_VAL &&
            uint32_t(task_header[1] >> 32) == inhibit,
        "Invalid Adam task header");
  auto saved = ReadPhysical<2>(vm, adam + 0x120);
  Check(bool(saved[0] & 0x200) == !desktop && saved[1] > stk + 24 &&
            saved[1] <= top &&
            ReadPhysical<1>(vm, adam + 0x310)[0] == stk &&
            ReadPhysical<3>(vm, stk) ==
                std::array<uint64_t, 3>{0, top - stk - 24, 0},
        "Invalid Adam stack record");
  std::smatch match;
  Check(std::regex_search(registers, match, std::regex(R"(RSP=([0-9a-f]+))")),
        "Missing kernel stack pointer");
  uint64_t rsp = std::stoull(match[1].str(), nullptr, 16);
  if (desktop) {
    const auto idle_stk = ReadPhysical<1>(vm, idle + 0x310)[0];
    Check(idle_stk > 16, "Missing idle task stack");
    const auto idle_header = ReadPhysical<3>(vm, idle_stk);
    const auto allocation = ReadPhysical<2>(vm, idle_stk - 16);
    const auto data_heap = ReadPhysical<1>(vm, idle + 0x28)[0];
    Check(idle_header[0] == 0 && idle_header[1] >= 0x40000 &&
              idle_header[2] == 0 &&
              allocation == std::array<uint64_t, 2>{data_heap, idle_header[1] + 40} &&
              rsp == idle_stk + 24 + idle_header[1],
          "Halted CPU is not on the idle task's stack");
  } else
    Check(rsp > stk + 24 && rsp <= top, "Kernel is not running on Adam's stack");

  const auto cur_dir = ReadPhysical<1>(vm, adam + 0x70)[0];
  uint64_t fpu = ram_end - 0x210, hash = ram_end - 0x248;
  Check(cur_dir && (desktop || cur_dir == ram_end - 0x260) &&
            (ReadPhysical<1>(vm, cur_dir)[0] & 0xFFFFFFFFFFFF) == 0x656D6F482F,
        "Invalid Adam working directory");
  const auto dir_owner = cur_dir == ram_end - 0x260 ? fixed + 0x1188 : owner;
  VerifyCompilerAllocation(vm, cur_dir, dir_owner, sizeof("/Home"));
  Check(ReadPhysical<1>(vm, adam + 0x1B0)[0] == fpu &&
            ReadPhysical<1>(vm, fpu, 'h')[0] == 0x37F,
        "Invalid Adam FPU image");
  const auto adam_hash = ReadPhysical<1>(vm, adam + 0x3D0)[0];
  Check((adam_hash != hash) == desktop &&
            ReadPhysical<4>(vm, hash) ==
                std::array<uint64_t, 4>{0, 1023, 0, top + 0x28},
        "Invalid Adam hash table");

  auto idle_hash = ReadPhysical<1>(vm, idle + 0x3D0)[0];
  Check(ReadPhysical<1>(vm, idle_hash)[0] == adam_hash,
        "Idle task does not inherit Adam's hash table");
  std::vector<uint64_t> slots;
  for (auto cached = ReadPhysical<1>(vm, owner + 0x98)[0]; cached;) {
    Check(!(cached & 7) &&
              std::find(slots.begin(), slots.end(), cached) == slots.end(),
          "Invalid cached 56-byte heap slot chain");
    auto slot = ReadPhysical<2>(vm, cached);
    Check(slot[1] == 56, "Invalid cached 56-byte heap slot size");
    slots.push_back(cached);
    cached = slot[0];
  }
}
