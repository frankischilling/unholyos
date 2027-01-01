#pragma once

#include "../Adam/Gr/GrGlbls.UHPP"
#include "TestTaskStack.hpp"
#include <bit>
#include <map>

// The bit tables and extensions are small. Two larger allocations use whole pages.
constexpr uint64_t late_used = 2*(256+sizeof(CMemUsed)) +
    EXT_EXTS_NUM*sizeof(void *)+sizeof(CMemUsed) + (10+9)*512-2*sizeof(CMemBlk);
constexpr uint64_t fault_used = 0x7E8;
constexpr uint64_t drive_pages = 7 + 9, drive_alloced = drive_pages * 512;
constexpr uint64_t drive_used = drive_alloced - 2*sizeof(CMemBlk) + 24+24+16 + 3*sizeof(CMemUsed);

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
    {"ST_FSTK_REGS", "ST0\0ST1\0ST2\0ST3\0ST4\0ST5\0ST6\0ST7\0", 8}};

constexpr CDefineList adam_defines[]{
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
    adam_defines[0],adam_defines[1],adam_defines[2],
    {"ST_SPRITE_ED_MENU",
     "Select/Unselect All\0 \0Select\0Select Rects\0Unselect\0Unselect Rects\0"
     "Shift Points\0Shift Rects\0Shift Selected\0Transform Selected\0Set Origin\0"
     "Insert Shift SubOrigin\0Edit as Text\0Insert Clip\0Main Menu\0", 15},
    {"ST_SPRITE_BITMAP_MENU",
     "Exit\0Main Menu\0Color\0Dither Color\0Width\0Point\0Line\0Arrow\0"
     "Rect\0Circle\0Text\0Text Box\0Text Diamond\0Flood Fill\0"
     "Flood Fill Not Color\0PolyLine\0PolyPoint\0Copy\0Delete\0Paste\0"
     "Paste Transparent\0Find and Replace\0Trim to Extents\0Add Outline\0"
     "Etch\0Undo\0Save GR\0", 27},
    {"ST_RAINBOW_10",
     "BLACK\0BROWN\0RED\0LTRED\0YELLOW\0GREEN\0BLUE\0PURPLE\0LTGRAY\0WHITE\0",
     10},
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
  constexpr size_t header=sizeof(CMemUsed);
  std::array<uint64_t, 3> totals{};
  for (const auto &list : lists) {
    totals[0] += list.count;
    totals[1] += list.data.size();
    // One definition, its name, source link, text and string index.
    totals[2] += 5*header+sizeof(CHashDefineStr)+16+list.count*8 +
                 ((list.name.size()+8)&~size_t{7})+((list.data.size()+7)&~size_t{7});
  }
  return totals;
}

constexpr size_t list_overhead=5*(sizeof(CMemUsed)-16);
static_assert(std::size(system_defines) == 10 &&
              DefineListTotals(system_defines) ==
                  std::array<uint64_t, 3>{170, 980, 4376+std::size(system_defines)*list_overhead});
static_assert(DefineListTotals(compiler_defines) ==
              std::array<uint64_t, 3>{207, 946, 5472+std::size(compiler_defines)*list_overhead});
static_assert(std::size(adam_defines) == 3 &&
              DefineListTotals(adam_defines) ==
                  std::array<uint64_t, 3>{121, 365, 1952+std::size(adam_defines)*list_overhead});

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
  uint64_t link, lines, start, base, limit;
};

static std::pair<uint64_t,uint64_t> KernelPayloadBounds(CMonitor &vm)
{
  constexpr uint64_t image=0x7C00;
  const auto header=ReadPhysical<4>(vm,image);
  Check(header[2]>=32 && header[2]<=header[3] && header[3]<=0x96600-image,
        "Invalid kernel payload bounds for definition literals");
  return {image+32,image+header[2]};
}

static uint64_t DefineAddress(const std::string &link,uint64_t begin,uint64_t end)
{
  Check(link.starts_with("AD:0x"),"Missing definition source address");
  uint64_t pc=0;
  const auto *last=link.data()+link.size();
  auto parsed=std::from_chars(link.data()+5,last,pc,16);
  Check(parsed.ec==std::errc{} && parsed.ptr==last && pc>=begin+5 && pc<end,
        ("Definition source outside its module "+link).c_str());
  return pc;
}

static uint64_t DefineListCaller(CMonitor &vm,const std::string &link,
                                 uint64_t begin,uint64_t end,uint64_t loader)
{
  const auto pc=DefineAddress(link,begin,end);
  const auto call=ReadPhysical<1>(vm,pc-5)[0];
  Check(uint8_t(call)==0xE8 && pc+int32_t(call>>8)==loader,
        ("Definition source does not follow the list loader call "+link).c_str());
  return pc;
}

// The fixed table holds both the loader's records and the declarations
// published by StartOS. Account for every heap block in just one walk.
static bool BootRecord(CMonitor &vm,const CBootSymbols &symbols,uint32_t type,uint64_t name)
{
  switch (type&HTG_TYPE_MASK) {
  case 0:
  case HTT_MODULE:
  case HTT_IMPORT_SYS_SYM:
    return true;
  case HTT_EXPORT_SYS_SYM:
    return symbols.kernel_names.contains(ReadGuestName(vm,name));
  case HTT_DEFINE_STR: {
    auto str=ReadGuestName(vm,name);
    auto named=[&](const auto &list) {return list.name==str;};
    return std::ranges::any_of(system_defines,named) || std::ranges::any_of(compiler_defines,named);
  }
  default:
    return false;
  }
}

static uint64_t VerifyKernelSymbols(CMonitor &vm, uint64_t table_body,
                                    const CBootSymbols &symbols,
                                    std::string_view output,
                                    uint64_t owner, uint64_t &graphics, uint64_t &music,
                                    uint64_t &winmgr_slot, uint64_t &disk,
                                    uint64_t &key_device, uint64_t &god,
                                    const CCompilerState &compiler, bool desktop,uint64_t loader,
                                    const CBootMaps &native_maps,
                                    std::vector<CNativeSourceMap> &maps)
{
  uint64_t used = 0;
  std::set<uint64_t> seen_entries;
  std::array<uint64_t, 2> map_count{};
  std::set<std::string> data_links;
  char link_drive=0;
  const std::map<std::string,unsigned> key_tables{
      {"NORMAL_KEY_SCAN_DECODE_TABLE",3},{"SHIFT_KEY_SCAN_DECODE_TABLE",9},
      {"CTRL_KEY_SCAN_DECODE_TABLE",15},{"scan_code_map",157},{"num_lock_map",179}};
  std::set<std::string> keyboard_links;
  bool kernel=false;
  std::array<bool, std::size(system_defines)> system_seen{};
  std::set<uint64_t> define_callers;
  std::array<bool, std::size(compiler_defines)> compiler_seen{};
  uint64_t system_define_used = 0, compiler_define_used = 0;
  const auto [kernel_payload_begin,kernel_payload_end]=KernelPayloadBounds(vm);
  for (uint64_t i = 0; i < 1024; i += 64) {
    auto buckets = ReadPhysical<64>(vm, table_body + i * 8);
    for (size_t j = 0; j < buckets.size(); j++) {
      for (uint64_t addr = buckets[j]; addr;) {
        Check(addr >= sizeof(CMemUsed) && seen_entries.insert(addr).second, "Bad boot hash chain");
        auto entry = ReadAllocation<9>(vm,addr);
        auto type = static_cast<uint32_t>(entry[4]);
        if (desktop && !BootRecord(vm,symbols,type,entry[3])) {
          addr=entry[2];
          continue;
        }
        bool module = type == 0x01004000;
        bool define = type == 4;
        bool imported=type==2 || type==0;
        Check((module || define || imported || type == 0x08000001) &&
                  entry[0] == owner &&
                  entry[1] == (module     ? BootAllocationSize(48)
                               : define   ? BootAllocationSize(88)
                               : imported ? BootAllocationSize(sizeof(CHashImport))
                                          : BootAllocationSize(72)) &&
                  entry[3] >= sizeof(CMemUsed),
              "Invalid boot symbol allocation");
        auto name = ReadAllocation(vm,entry[3]);
        Check(name[0] == owner && name[1]>=sizeof(CMemUsed)+8 && name[1]<=sizeof(CMemUsed)+64 &&
                  !(name[1] & 7),
              "Invalid boot symbol name allocation");
        std::string str;
        bool ended = false;
        for (uint64_t k = 0; k < name[1]-sizeof(CMemUsed) && !ended; k += 8) {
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
                  BootAllocationSize(str.size()+1) == name[1],
              "Invalid boot symbol name");
        uint64_t hash = 0;
        for (unsigned char ch : str)
          hash = std::rotl(hash, 1) + ch;
        hash += (hash >> 16) + ((hash >> 15) & 1);
        Check((hash & 1023) == i + j, "Boot symbol in the wrong bucket");
        if (imported)
          Check(CompilerDocImport(str) ? type==(compiler.initialized ? 0u : 2u)
                                       : type==2 && str==compiler.unresolved,
                "Unexpected boot import");
        if (define) {
          const auto system_define =
              std::find_if(std::begin(system_defines), std::end(system_defines),
                           [&](const auto &list) { return list.name == str; });
          const auto compiler_define = std::find_if(
              std::begin(compiler_defines), std::end(compiler_defines),
              [&](const auto &list) { return list.name == str; });
          const bool system_list=system_define!=std::end(system_defines);
          const bool compiler_list=compiler_define!=std::end(compiler_defines);
          Check(system_list || compiler_list,"Unexpected definition in the kernel table");
          Check(system_list || compiler.init_started,
                "Definition was created before its initialization phase");
          const auto &expected=system_list ? *system_define : *compiler_define;
          auto &seen=system_list ? system_seen[system_define-std::begin(system_defines)] :
                                   compiler_seen[compiler_define-std::begin(compiler_defines)];
          Check(!seen, "Duplicate boot definition");
          seen = true;
          auto def = ReadPhysical<11>(vm, addr);
          const uint64_t entries = expected.count,
                         data_size = expected.data.size();
          Check(def[10] == entries && def[3] >= sizeof(CMemUsed) && def[8] >= sizeof(CMemUsed) &&
                    def[9] >= sizeof(CMemUsed),
                "Invalid boot definition");
          const auto link = ReadAllocation(vm,def[3]);
          const auto data = ReadAllocation(vm,def[8]);
          const auto index = ReadAllocation(vm,def[9]);
          Check(link == std::array<uint64_t, 2>{owner,BootAllocationSize(16)} &&
                    data == std::array<uint64_t, 2>{owner,
                                                    BootAllocationSize(data_size)} &&
                    index == std::array<uint64_t, 2>{owner, sizeof(CMemUsed) + entries * 8},
                "Invalid boot definition allocation");
          Check(!def[4] && !def[5] && !def[6] && !def[7] &&
                    GuestBytesEqual(vm, def[8], expected.data),
                "Boot definition data differs");
          const auto source = ReadPhysical<1>(vm, def[9])[0];
          const auto literal_begin =
              compiler_list ? compiler.payload_begin : kernel_payload_begin;
          const auto literal_end =
              compiler_list ? compiler.payload_end : kernel_payload_end;
          auto pc=DefineListCaller(vm,ReadGuestName(vm,def[3]),literal_begin,literal_end,loader);
          Check(define_callers.insert(pc).second,"Boot lists share a source address");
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
          auto &definition_used=system_list ? system_define_used : compiler_define_used;
          definition_used += entry[1] + name[1] + link[1] + data[1] + index[1];
          used += link[1] + data[1] + index[1];
        }
        if (type==0x08000001 && native_maps.present[0] && native_maps.present[1])
          Check(entry[5],("Missing source link for "+str).c_str());
        if (type==0x08000001 && key_tables.contains(str) && entry[5]) {
          auto link="FL:::/Kernel/SerialDev/Keyboard.HC.Z,"+
                    std::to_string(key_tables.at(str));
          Check(!entry[6] && !entry[7] && ReadGuestName(vm,entry[5])==link &&
                    keyboard_links.insert(str).second,"Invalid keyboard table link");
          used+=VerifyCompilerAllocation(vm,entry[5],owner,link.size()+1);
        } else if (type==0x08000001 && entry[5] && !entry[7]) {
          const auto link=ReadGuestName(vm,entry[5]);
          const auto it=native_maps.labels.find(str);
          if (!link_drive && link.size()>=4)
            link_drive=link[3];
          Check(!entry[6] && it!=native_maps.labels.end() && data_links.insert(str).second &&
                    link==std::string("FL:")+link_drive+":/"+it->second,
                ("Invalid data link for "+str).c_str());
          used+=VerifyCompilerAllocation(vm,entry[5],owner,link.size()+1);
        } else if (type == 0x08000001 && entry[7]) {
          const auto source = entry[5], map = entry[7], value = entry[10];
          const bool in_kernel =
              kernel_payload_begin <= value && value < kernel_payload_end;
          Check(source && map && native_maps.present[!in_kernel] &&
                    (in_kernel || (compiler.payload_begin <= value &&
                                   value < compiler.payload_end)),
                "Unexpected native source map");
          maps.push_back({source, map, value,
                          in_kernel ? kernel_payload_begin : compiler.payload_begin,
                          in_kernel ? kernel_payload_end : compiler.payload_end});
          ++map_count[!in_kernel];
        }
        kernel |= module && str == "/Kernel/Kernel";
        used += entry[1] + name[1];
        addr = entry[2];
      }
    }
  }
  {
    const auto dbg=symbols.exports.at("dbg");
    const auto fix=ReadPhysical<1>(vm,dbg+offsetof(CDbgGlbls,fix_file_line))[0];
    if (fix) {
      const auto link=ReadGuestName(vm,fix);
      Check(link.starts_with("FL:") &&
                output.find("UnholyOS: Fix "+link+"\r\n")!=output.npos,
            "The debugger's Fix link differs from the failed source report");
      used+=VerifyCompilerAllocation(vm,fix,owner,link.size()+1);
    }
    const auto crash = ReadPhysical<1>(
        vm, dbg + offsetof(CDbgGlbls, mp_crash))[0];
    used += VerifyCompilerAllocation(vm, crash, owner, sizeof(CMPCrash));
    Check(ReadPhysical<5>(vm, crash) == std::array<uint64_t, 5>{},
          "Secondary processor crash record was not clear at startup");
    const auto cache = ReadPhysical<1>(
        vm, dbg + offsetof(CDbgGlbls, fun_seg_cache))[0];
    used += VerifyCompilerAllocation(
        vm, cache, owner, FUN_SEG_CACHE_SIZE * sizeof(CFunSegCache));
  }
  {
    const auto winmgr=symbols.exports.at("winmgr");
    const auto timing = ReadPhysical<1>(vm, winmgr + offsetof(CWinMgrGlbls, t))[0];
    if (desktop)
      used += VerifyCompilerAllocation(vm, timing, owner, sizeof(CWinMgrTimingGlbls));
    else
      Check(!timing, "Window timing initialized before desktop startup");
  }
  graphics=symbols.exports.at("gr");
  music=symbols.exports.at("music");
  winmgr_slot=symbols.exports.at("sys_winmgr_task");
  key_device=symbols.exports.at("keydev");
  god=symbols.exports.at("god");
  disk=symbols.exports.at("blkdev");
  Check(kernel && symbols.exports.contains("HashDel") && symbols.exports.contains("HashSrcFileSet") &&
            symbols.exports.contains("PUT_STR") && graphics && winmgr_slot && disk &&
            key_device && god && music,
        "Missing boot symbols");
  Check(keyboard_links.size()==key_tables.size(),
        "Missing keyboard table links");
  Check(std::all_of(system_seen.begin(), system_seen.end(),
                    [](bool seen) { return seen; }) &&
            system_define_used == DefineListTotals(system_defines)[2],
        "System definitions or their allocation total differ");
  Check(
      std::all_of(compiler_seen.begin(), compiler_seen.end(),
                  [&](bool seen) { return seen == compiler.init_started; }) &&
          compiler_define_used == (compiler.init_started ? DefineListTotals(compiler_defines)[2] : 0u),
      "Compiler definitions or their allocation total differ by startup phase");
  std::cout << "Verified system definitions " << std::size(system_defines)
            << ", heap bytes " << system_define_used << '\n';
  std::cout << "Verified compiler definitions "
            << (compiler.init_started ? std::size(compiler_defines) : 0)
            << ", heap bytes " << compiler_define_used << '\n';
  for (const auto &[name,path]:native_maps.labels)
    if (!data_links.contains(name)) {
      const auto it=symbols.source_links.find(name);
      Check(it!=symbols.source_links.end() && it->second,
            ("Missing published data link for "+name).c_str());
      const auto link=ReadGuestName(vm,it->second);
      const auto expected=name=="sprite_elem_base_sizes" ? "Adam/Gr/SpriteNew.HC,6" : path;
      Check(link.starts_with("FL:::/") ||
                (link_drive && link==std::string("FL:")+link_drive+":/"+expected),
            ("Invalid published data link for "+name+": "+link).c_str());
    }
  Check(!link_drive || link_drive==char(ReadPhysical<1>(
            vm,disk+offsetof(CBlkDevGlbls,boot_drv_let))[0]),"Wrong data link drive");
  Check((map_count[0] != 0) == native_maps.present[0] &&
            (map_count[1] != 0) == native_maps.present[1],
        "Missing native source maps from boot media");
  if (!data_links.empty())
    std::cout<<"Verified "<<data_links.size()<<" data links on drive "<<link_drive<<"\n";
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
            hc[4] <= hc[3],
        "Invalid task heap controller");
  const auto sentinel=heap+offsetof(CHeapCtrl,next_um)-MEM_USED_NEXT;
#ifdef UNHOLYOS_HEAP_DEBUG
  uint64_t live=0,last=sentinel;
  for (uint64_t addr=hc[10]; addr!=sentinel;) {
    Check(addr && !(addr&7) && live<hc[4],"Invalid live allocation address");
    const auto header=ReadPhysical<6>(vm,addr);
    Check(header[0]==heap && header[4]==last && header[5]>=sizeof(CMemUsed) &&
          !(header[5]&7) && header[5]<=hc[4]-live,"Invalid live allocation header");
    live+=header[5];
    last=addr;
    addr=header[3];
  }
  Check(last==hc[11] && live==hc[4],"Invalid live allocation total or tail");
#else
  Check(hc[10]==sentinel && hc[11]==sentinel,"Unexpected live allocation links");
#endif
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
    malloc_free |= hc[9] >= addr + 24 && hc[9] <= addr + size - sizeof(CMemUnused) && !(hc[9] & 7);
    prev = addr;
    addr = block[0];
  }
  Check(bytes == result.alloced && prev == hc[7] && mergeable && malloc_free,
        "Invalid task heap accounting or links");
  return result;
}

#include "TestBootClasses.hpp"

#include "TestBootAdamSource.hpp"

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
                                       uint64_t owner, uint64_t winmgr)
{
  const auto manager_heap = ReadPhysical<1>(vm, winmgr + offsetof(CTask, data_heap))[0];
  Check(manager_heap && manager_heap != owner, "Missing window manager heap");
  const auto contexts = ReadPhysical<8>(vm, graphics);
  auto z_buf = ReadPhysical<1>(vm, graphics + 72)[0];
  Check(z_buf >= sizeof(CMemUsed) && ReadAllocation(vm,z_buf) ==
                           std::array<uint64_t, 2>{owner, 19 * 512 - 24},
        "Invalid startup window depth allocation");
  Check(ReadPhysical<1>(vm, graphics + 10480)[0] == 1,
        "Invalid initial graphics zoom");
  constexpr uint64_t flags[] = {0, 0x24000, 0x4000, 0x4000, 0, 0x4000};
  auto bitmap = ReadPhysical<1>(vm, graphics + 88)[0];
  Check(bitmap >= sizeof(CMemUsed) && ReadAllocation(vm,bitmap) ==
                            std::array<uint64_t, 2>{owner, 17 * 512 - 24},
        "Invalid startup window coverage allocation");
  const std::array<uint64_t, 4> depth{
      ReadPhysical<1>(vm, z_buf)[0],
      ReadPhysical<1>(vm, z_buf + (2 * 80 + 1) * 2, 'h')[0],
      ReadPhysical<1>(vm, z_buf + (2 * 80 + 41) * 2, 'h')[0],
      ReadPhysical<1>(vm, z_buf + 9592)[0]};
  // The tiled terminals cover Adam. AutoComplete sits above them at depth 5.
  constexpr std::array<uint64_t, 4> expected_depth{
      0x0001000100010001, 4, 3, 0x0003000300030003};
  auto coverage = ReadPhysical<1>(vm, bitmap)[0];
  auto highest = ReadPhysical<1>(vm, graphics + 96)[0];
  if (depth != expected_depth || coverage != 0x3A || highest != 5) {
    std::ostringstream message;
    message << "Invalid startup window depth or coverage (desktop, depth"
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
  Check(text_base >= sizeof(CMemUsed) && vga_text_cache >= sizeof(CMemUsed) &&
            ReadAllocation(vm,text_base) ==
                std::array<uint64_t, 2>{owner, 38 * 512 - 24} &&
            ReadAllocation(vm,vga_text_cache) ==
                std::array<uint64_t, 2>{owner, 19 * 512 - 24},
        "Invalid graphics text layer");
  used += (38 + 19) * 512 - 48;
  const auto tables = ReadPhysical<GR_SCRN_ZOOM_MAX + 1>(
      vm, graphics + offsetof(CGrGlbls, scrn_zoom_tables));
  Check(!tables[0], "Unexpected zoom level zero");
  for (size_t zoom = 1; zoom < tables.size(); zoom++) {
    VerifyCompilerAllocation(vm, tables[zoom], manager_heap, 256 * zoom);
    Check((ReadPhysical<1>(vm, tables[zoom])[0] & 0xFFFF) ==
              (((1ULL << zoom) - 1) << 8),
          "Invalid screen zoom table");
  }
  for (size_t i = 0; i < std::size(flags); ++i) {
    uint64_t dc = contexts[i + 2];
    Check(dc >= sizeof(CMemUsed) && std::count(contexts.begin(), contexts.end(), dc) == 1,
          "Missing or duplicate graphics device context");
    Check(ReadPhysical<4>(vm, dc) ==
              std::array<uint64_t, 4>{0, 0, (640ULL << 32) | 640,
                                      (flags[i] << 32) | 480},
          "Invalid graphics device context geometry");
    auto matrix = ReadPhysical<1>(vm, dc + 200)[0];
    auto body = ReadPhysical<1>(vm, dc + 384)[0];
    Check(matrix >= sizeof(CMemUsed) && body >= sizeof(CMemUsed), "Missing graphics buffer");
    auto context_alloc = ReadAllocation(vm,dc);
    auto matrix_alloc = ReadAllocation(vm,matrix);
    auto body_alloc = ReadAllocation(vm,body);
    Check(context_alloc == std::array<uint64_t, 2>{owner,BootAllocationSize(408)} &&
              matrix_alloc == std::array<uint64_t, 2>{owner,BootAllocationSize(128)} &&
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
  // GrSetUpTables runs on the manager. Only Adam's allocations count in used.
  const auto brushes = ReadPhysical<4 * GR_PEN_BRUSHES_NUM>(
      vm, graphics + offsetof(CGrGlbls, pen_brushes));
  for (auto brush : brushes)
    VerifyCompilerAllocation(vm, brush, manager_heap, sizeof(CDC));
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
          ? 0x8000000
          : 0x80000 + (0x8000000 - 0x80000) * pool_bytes / scale_limit;
  const auto cache = ReadPhysical<4>(vm, disk + 40);
  const std::array<uint64_t, 3> sizes{
      BootAllocationSize(request), CompilerAllocationSize(cache_header),
      CompilerAllocationSize(buckets * 2 * 8)};
  BlockRanges allocations;
  for (size_t i = 0; i < sizes.size(); ++i) {
    const uint64_t ptr = cache[i], size = sizes[i];
    Check(ptr >= sizeof(CMemUsed) && !(ptr & 7) &&
              std::any_of(ranges.begin(), ranges.end(), [&](const auto &range) {
                return ptr - sizeof(CMemUsed) >= range.first && ptr - sizeof(CMemUsed) <= range.second &&
                       size <= range.second - (ptr - sizeof(CMemUsed));
              }) &&
              ReadAllocation(vm,ptr) ==
                  std::array<uint64_t, 2>{owner, size},
          "Invalid boot disk cache allocation or owner");
    allocations.emplace_back(ptr - sizeof(CMemUsed), ptr - sizeof(CMemUsed) + size);
  }
  std::sort(allocations.begin(), allocations.end());
  Check(allocations[0].second <= allocations[1].first &&
            allocations[1].second <= allocations[2].first,
        "Overlapping boot disk cache allocations");
  const uint64_t count = (sizes[0] - sizeof(CMemUsed)) / cache_record;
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
                                         uint64_t owner, uint64_t pool_bytes,
                                         const BlockRanges &ranges)
{
  constexpr uint64_t drive_count = 26, drive_size = 160, sector_size = 512;
  const auto drives = ReadPhysical<1>(vm, disk + 88)[0];
  const auto boot_drive = ReadPhysical<1>(vm, 0x100368)[0];
  auto allocation = [&](uint64_t ptr, uint64_t bytes) {
    const auto size = BootAllocationSize(bytes);
    Check(ptr >= sizeof(CMemUsed) && !(ptr & 7) &&
              std::any_of(ranges.begin(), ranges.end(), [&](const auto &range) {
                return ptr - sizeof(CMemUsed) >= range.first && ptr - sizeof(CMemUsed) <= range.second &&
                       size <= range.second - (ptr - sizeof(CMemUsed));
              }) &&
              ReadAllocation(vm,ptr) ==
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
      Check(!drv[14] && !drv[17], "Unmounted drive retains a FAT sector allocation");
      continue;
    }
    // The fixed-area DVD tests have the RAM drive and no writable IDE disk.
    if (i == 'B' - 'A') {
      const auto device = drv[13];
      Check(device &&
                ReadPhysical<1>(vm, device + offsetof(CBlkDev, type), 'w')[0] == BDT_RAM,
            "Expected the startup RAM device on B");
      const auto ram =
          ReadPhysical<1>(vm, device + offsetof(CBlkDev, RAM_dsk))[0];
      const auto blocks = pool_bytes >= 0x80000000
                              ? 0x40000
                              : 2048 + (0x40000 - 2048) * pool_bytes / 0x80000000;
      const auto bytes = allocation(ram, blocks * sector_size);
      Check(drv[2] == 88 && drv[2] + drv[3] == (bytes - sizeof(CMemUsed)) / sector_size &&
                drv[8] == drv[9] + 1 && drv[9] == drv[2] + CeilDiv(drv[3], 4096),
            "Invalid boot RAM drive size or RedSea layout");
      used += bytes;
      // The fixed-area boot media have no probes that write to B.
      const auto links = ReadPhysical<2>(vm, addr + offsetof(CDrv, next_free));
      Check(!links[0] && !links[1], "Unexpected allocation on the startup RAM drive");
    } else
      Check(addr == boot_drive, "Unexpected mounted drive");
    Check((drv[1] >> 48) == 1 &&
              drv[6] == drv[7] && drv[6] > drv[2] &&
              drv[9] >= drv[6] && !drv[14] && !drv[15] &&
              drv[16] <= drv[9] - drv[6],
          "Unexpected mounted drive or dirty boot FAT sector cache");
    used += allocation(drv[17], sector_size);
    ++mounted;
  }
  Check(mounted == (boot_drive ? 2u : 1u),
        "Missing boot drive FAT sector cache");
  std::cout << "Verified mounted drive sector caches " << mounted
            << ", heap bytes " << used << '\n';
  return used;
}

#include "TestBootDocs.hpp"

static uint64_t VerifyKeyDevHeap(CMonitor &vm, uint64_t head, uint64_t owner,
                                 bool desktop,
                                 const CBootSymbols &symbols)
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
      if (desktop) {
        desc = "Cmd /Scrn Shot to Clip";
        Check(handlers[i]==symbols.exports.at("CtrlAltS"),"Wrong screen capture handler");
      }
      break;
    case 'T': desc = "Cmd /Terminal Window"; break;
    case 'V': desc = "Cmd /VGA Flush"; break;
    case 'X': desc = "Cmd /Kill Focused Task"; break;
    case 'Z':
      if (desktop) {
        desc = "Cmd /Zoom In";
        shift_desc = "Cmd /Zoom Out";
        Check(handlers[i]==symbols.exports.at("CtrlAltZ"),"Wrong zoom handler");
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

  const size_t first = desktop ? 0 : 1;
  const size_t end = desktop ? 4 : 3;
  constexpr uint64_t priorities[]{0x20000000, 0x40000000, 0x60000000, 0x80000000};
  uint64_t entry = fields[0], last = head;
  for (size_t i = first; i < end; ++i) {
    Check(entry != head, "Missing key device entry");
    used += VerifyCompilerAllocation(vm, entry, owner, sizeof(CKeyDevEntry));
    auto record = ReadPhysical<6>(vm, entry);
    Check(record[1] == last && record[2] == priorities[i] &&
              record[3] == (i == 0 || i == 3 ? KDF_HAS_DESCS : 0) &&
              record[4] && record[5],
          "Invalid key device entry");
    last = entry;
    entry = record[0];
  }
  Check(entry == head && fields[1] == last, "Invalid key device list");
  return used;
}

static uint64_t VerifyDolDocHash(CMonitor &vm,uint64_t address,uint64_t owner,
                                  bool doc_ready)
{
  const auto table=ReadPhysical<1>(vm,address)[0];
  if (!doc_ready) {
    Check(!table,"DolDoc initialized before MakeDoc");
    return 0;
  }
  uint64_t used=VerifyCompilerAllocation(vm,table,owner,sizeof(CHashTable));
  const auto head=ReadPhysical<4>(vm,table);
  Check(!head[0] && head[1]==511 && !head[2],"Invalid DolDoc hash table");
  used+=VerifyCompilerAllocation(vm,head[3],owner,512*sizeof(uint64_t));
  constexpr std::array<unsigned,3> count{DOCT_TYPES_NUM,62,16};
  std::array<uint64_t,3> seen{};
  for (auto bucket : ReadPhysical<512>(vm,head[3]))
    for (auto entry=bucket;entry;) {
      used+=VerifyCompilerAllocation(vm,entry,owner,sizeof(CHashGeneric));
      const auto symbol=ReadPhysical<4>(vm,entry);
      const auto type=uint32_t(symbol[2]);
      Check(type==1 || type==2 || type==4,"Invalid DolDoc hash entry type");
      const auto group=std::countr_zero(type);
      const auto index=symbol[3];
      Check(index<count[group] && !(seen[group]&(1ull<<index)),
            "Invalid or repeated DolDoc hash entry index");
      seen[group]|=1ull<<index;
      const auto name=ReadGuestName(vm,symbol[1]);
      Check(!name.empty(),"Empty DolDoc hash entry name");
      used+=VerifyCompilerAllocation(vm,symbol[1],owner,name.size()+1);
      entry=symbol[0];
    }
  for (size_t group=0;group<count.size();group++)
    Check(seen[group]==(1ull<<count[group])-1,"Missing DolDoc hash entries");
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
  const auto boot_cpu = BootCPU(vm);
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

static uint64_t VerifyEditorMenu(CMonitor &vm,uint64_t menu,uint64_t heap,
                                 uint64_t task)
{
  const auto root=ReadPhysical<3>(vm,menu);
  Check(!root[0] && root[2]==task,"Invalid startup editor menu header");
  uint64_t used=VerifyCompilerAllocation(vm,menu,heap,sizeof(CMenu));
  auto group=root[1];
  // The distribution's pinned menu has six headings and 55 commands.
  constexpr std::string_view names[]{"File","Edit","Insert","Program","View","Help"};
  unsigned entries=0;
  for (auto name:names) {
    Check(group && ReadGuestName(vm,group+offsetof(CMenuEntry,name))==name,
          "Missing startup editor menu heading");
    used+=VerifyCompilerAllocation(vm,group,heap,sizeof(CMenuEntry));
    const auto links=ReadPhysical<2>(vm,group);
    Check(links[1],"Empty startup editor pull-down");
    for (auto entry=links[1];entry;) {
      Check(++entries<=55,"Too many startup editor menu commands");
      used+=VerifyCompilerAllocation(vm,entry,heap,sizeof(CMenuEntry));
      const auto item=ReadPhysical<2>(vm,entry);
      Check(!item[1],"Startup editor menu command contains a submenu");
      entry=item[0];
    }
    group=links[0];
  }
  Check(!group && entries==55,"Invalid startup editor menu size");
  return used;
}

static uint64_t VerifyAutoCompleteIndex(CMonitor &vm,const CBootSymbols &symbols,uint64_t owner)
{
  const auto ac=ReadPhysical<5>(vm,symbols.exports.at("ac"));
  const auto dict=ReadPhysical<3>(vm,symbols.exports.at("acd"));
  Check(ac[0] && ac[1] && !(ac[3]&ACF_INIT_IN_PROGRESS) && ac[4],
        "AutoComplete did not finish startup");
  const auto head=ReadPhysical<4>(vm,ac[1]);
  Check(!head[0] && head[1]==2047 && !head[2] && head[3],
        "AutoComplete did not build the startup index");
  auto used=VerifyCompilerAllocation(vm,ac[1],owner,sizeof(CHashTable))+
            VerifyCompilerAllocation(vm,head[3],owner,2048*sizeof(uint64_t));
  if (ac[2])
    used+=VerifyCompilerAllocation(vm,ac[2],owner,ReadGuestName(vm,ac[2]).size()+1);
  if (dict[0])
    used+=VerifyCompilerAllocation(vm,dict[0],owner,dict[1]);
  uint64_t words=0,definitions=0;
  for (auto bucket:ReadPhysical<2048>(vm,head[3]))
    for (auto entry=bucket;entry;) {
      const auto item=ReadPhysical<4>(vm,entry);
      const auto type=uint32_t(item[2])&HTG_TYPE_MASK;
      if (type==HTT_WORD) {
        Check(++words<=ac[0] && (item[3]>>32),"Invalid AutoComplete source word");
        used+=VerifyCompilerAllocation(vm,entry,owner,sizeof(CHashAC));
        // Compressed source files can contain words longer than a symbol name.
        const auto word=ReadGuestName(vm,item[1],16*1024*1024);
        Check(!word.empty(),"Empty AutoComplete word");
        used+=VerifyCompilerAllocation(vm,item[1],owner,word.size()+1);
      } else {
        Check(type==HTT_DICT_WORD && ++definitions<=dict[2] &&
              item[1]==entry+sizeof(CHashGeneric),"Invalid dictionary entry");
        used+=VerifyCompilerAllocation(vm,entry,owner,sizeof(CHashGeneric)+
                                       ReadGuestName(vm,item[1]).size()+1);
      }
      entry=item[0];
    }
  Check(words==ac[0] && definitions==dict[2],"AutoComplete word counts differ");
  return used;
}

static void VerifyPools(CMonitor &vm,
                        uint64_t heap, uint64_t ram_end,
                        const std::string &output, uint64_t range_bytes,
                        uint64_t symbol_used, uint64_t key_device_used,
                        const std::vector<CTestE820> &e820, uint64_t idle,
                        uint64_t graphics, uint64_t music, uint64_t disk, uint64_t winmgr, uint64_t left,
                        uint64_t right, uint64_t pane, uint64_t god, bool desktop,
                        const CCompilerState &compiler,const CBootSymbols &symbols,
                        std::span<const CNativeSourceMap> maps,const CBootMedia &media)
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

  const uint64_t expected_data_hc = pool ? limit-3*page+sizeof(CMemBlk)+sizeof(CMemUsed) : adam_hc;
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
    const auto left = ReadPhysical<1>(vm, adam + offsetof(CTask, pix_left))[0];
    const auto top = ReadPhysical<1>(vm, adam + offsetof(CTask, pix_top))[0];
    const auto [scroll_x, scroll_y] =
        ReadPhysical<2>(vm, adam + offsetof(CTask, scroll_x));
    bool mouse=false;
    // LexExcept flushes Adam's messages before entering Dbg. A final
    // Enter release may arrive after G or the Q35 port prompt returns.
    const bool resumed=output.find("Exit Dbg",output.find("!!! Type \"Fix;\" !!!"))!=
                       std::string::npos;
    bool allow_enter_release=resumed || output.find(DVD_PORT_PROMPT)!=std::string::npos;
    uint64_t prev=srv;
    for (uint64_t job=queues[0];job!=srv;) {
      Check(job>sizeof(CMemUsed) && initial_message_used<2*BootAllocationSize(112),"Invalid initial input queue");
      auto initial=ReadPhysical<14>(vm,job);
      Check(initial[1]==prev && initial[2]==srv && initial[3]==1 && !initial[13],
            "Invalid initial input message");
      if (initial[5]==MSG_MS_MOVE) {
        Check(!mouse && initial[9]==GR_WIDTH/2-left-scroll_x &&
                  initial[10]==GR_HEIGHT/2-top-scroll_y,
              "Invalid initial mouse position message");
        mouse=true;
      } else {
        Check(allow_enter_release && initial[5]==MSG_KEY_UP && initial[9]=='\n' &&
                  (initial[10]&SCF_KEY_UP),
              ("Unexpected initial key message "+std::to_string(initial[5])+
               ", character "+std::to_string(initial[9])+
               ", scan code "+std::to_string(initial[10])).c_str());
        allow_enter_release=false;
      }
      auto allocation=ReadAllocation(vm,job);
      Check(allocation[0]==expected_data_hc && allocation[1]==BootAllocationSize(112),
            "Invalid initial input message allocation");
      initial_message_used+=allocation[1];
      prev=job;
      job=initial[0];
    }
    Check(prev==queues[1],"Invalid initial input queue tail");
    Check(mouse!=resumed,"Unexpected initial mouse position after startup input");
  }
  uint64_t graphics_used = 0;
  if (desktop) {
    graphics_used = VerifyGraphicsContexts(vm, graphics, expected_data_hc, winmgr);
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
  std::smatch raw_screen;
  Check(std::regex_search(output,raw_screen,
                         std::regex(R"(raw screen (0x[0-9a-f]+))")),
        "Missing raw screen image");
  const uint64_t raw=std::stoull(raw_screen[1].str(),nullptr,16);
  constexpr uint64_t raw_used=76*page-24;
  Check(raw && ReadAllocation(vm,raw)==
                   std::array<uint64_t,2>{expected_data_hc,raw_used},
        "Invalid raw screen image allocation");
  // Five 32-byte FIFO records, two 8-byte packet buffers, two 4 KiB
  // byte buffers, and one 32 KiB scan-code buffer, including heap headers.
  constexpr uint64_t fifo_used = 5 * (32 + sizeof(CMemUsed)) + 2 * (8 + sizeof(CMemUsed)) +
                                 2 * (9 * page - 24) + 65 * page - 24;
  auto code = VerifyHeap(vm, adam_hc, code_pool, adam);
  auto data = pool ? VerifyHeap(vm, expected_data_hc, pool, adam) : CTestHeap{};
  const auto adam_table = ReadPhysical<1>(vm, adam + 0x3D0)[0];
  const auto kernel_table = ram_end - (sizeof(CFPU)+24+sizeof(CMemUsed)+sizeof(CHashTable));
  std::array<uint64_t, 2> source_used{};
  if (desktop) {
    Check(adam_table==kernel_table,"Adam replaced the table inherited by the idle tasks");
    VerifyAdamClassRecords(vm,adam_table,adam_hc,expected_data_hc,code,
                           pool ? data : code,symbols.exports.at("cmp"));
    CAdamSourceAllocations graph(vm, adam_hc, expected_data_hc,
                                 code, pool ? data : code);
    std::smatch retained;
    Check(std::regex_search(output, retained, std::regex(R"(retained code (0x[0-9a-f]+))")),
          "Missing retained Adam code list");
    source_used = graph.Verify(adam_table,graphics,music,
                               std::stoull(retained[1].str(), nullptr, 16),compiler,symbols,maps,
                               media.heap_log,media.mem_rep,media.help_files);
  } else
    Check(adam_table == kernel_table, "Compiler failure published Adam sources");
  const uint64_t code_bytes = ram_end - heap + limit - code_base;
  const uint64_t cache_used =
      VerifyDiskCache(vm, disk, expected_data_hc, pool ? data_bytes : code_bytes,
                      pool ? data.ranges : code.ranges);
  const uint64_t sector_cache_used =
      VerifyDriveSectorCaches(vm, disk, expected_data_hc,
                              pool ? data_bytes : code_bytes,
                              pool ? data.ranges : code.ranges);
  const uint64_t registry_used =
      desktop ? VerifyRegistryHeap(vm, expected_data_hc, adam, symbols) : 0;
  const uint64_t clipboard_used =
      desktop ? VerifyClipboardHeap(vm, expected_data_hc, adam, symbols) : 0;
  const uint64_t terminal_used =
      desktop ? VerifyAdamTerminalHeap(vm, expected_data_hc, adam) : 0;
  std::smatch menu_report;
  uint64_t adam_menu=0,editor_menu_used=0;
  if (desktop && std::regex_search(output,menu_report,
                                    std::regex(R"(editor menu (0x[0-9a-f]+))"))) {
    adam_menu=ReadPhysical<1>(vm,adam+offsetof(CTask,cur_menu))[0];
    Check(adam_menu && adam_menu==std::stoull(menu_report[1].str(),nullptr,16),
          "Adam's editor menu changed during startup");
    editor_menu_used=VerifyEditorMenu(vm,adam_menu,expected_data_hc,adam);
  }
  // The two God FIFOs each use a 32-byte record and a 16 KiB buffer.
  const uint64_t god_fifo_used = desktop ? 2 * (32 + sizeof(CMemUsed) + 33 * page - 24) : 0;
  const uint64_t god_vocab_used =
      VerifyGodVocabulary(vm, god, expected_data_hc, desktop);
  // DskChg replaces the initial /Home only after a successful mount.
  const auto home=ReadPhysical<1>(vm,disk+offsetof(CBlkDevGlbls,home_dir))[0];
  const auto home_used=home ? VerifyCompilerAllocation(vm,home,expected_data_hc,8) : 0;
  // The fixed-area tests probe the DVD once. BootDVDProbe returns before
  // Free(img) on a match. Cancelling the Q35 prompt leaves no allocation.
  const auto probe_used=home ? BootAllocationSize(DVD_BLK_SIZE) : 0;
  const auto directory = ReadPhysical<1>(vm, adam + 0x70)[0];
  const auto directory_header = ReadAllocation(vm,directory);
  const uint64_t directory_data_used=home ? directory_header[1] : 0;
  const auto cpu_used = VerifyCompilerAllocation(vm, BootCPU(vm), adam_hc,
                                                  MP_PROCESSORS_NUM * sizeof(CCPU));
  const uint64_t tss_used = VerifyBootstrapTSS(vm, expected_data_hc);
  const uint64_t doc_hash_used=VerifyDolDocHash(vm,symbols.exports.at("doldoc"),
                                                expected_data_hc,desktop);
  const uint64_t boot_used = range_bytes + late_used + symbol_used +
                             drive_used + home_used + initial_message_used + graphics_used +
                             raw_used + fifo_used + key_device_used +
                             compiler.data_used + cache_used + sector_cache_used + probe_used +
                             source_used[1] + registry_used + clipboard_used + terminal_used +
                             editor_menu_used + doc_hash_used +
                             (desktop?VerifyAutoCompleteIndex(vm,symbols,expected_data_hc):0) +
                             god_fifo_used +
                             god_vocab_used + directory_data_used + tss_used;
  // Adam/InsReg retains the linked code and strings for StrCpy, the two
  // HashPublic calls and Print. Each size includes its heap header.
  const uint64_t registry_code_used = desktop ? 24+48+40+40+4*sizeof(CMemUsed) : 0;
  uint64_t code_used = BootAllocationSize(sizeof(CFPU)+15+8) +
                       BootAllocationSize(sizeof(CHashTable)) +
                       BootAllocationSize(TASK_HASH_TABLE_SIZE*sizeof(void *)) +
                       BootAllocationSize(MEM_DFT_STK+sizeof(CTaskStk)) +
                       (home ? 0 : BootAllocationSize(6)) + fault_used + cpu_used +
                       compiler.code_used + source_used[0] +
                       registry_code_used + (pool ? BootAllocationSize(sizeof(CHeapCtrl)) : boot_used);
  uint64_t data_used = boot_used, data_alloced = 0;
  BlockRanges data_used_ranges;
  for (auto task : {idle, winmgr, pane, left, right}) {
    if (!task)
      continue;
    auto heaps = ReadPhysical<2>(vm, task + 0x20);
    auto task_allocation = ReadAllocation(vm,task);
    auto code_hc = ReadAllocation(vm,heaps[0]);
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
    const bool terminal_menu=adam_menu && (task==left || task==right || task==pane);
    if (terminal_menu) {
      const auto menu=ReadPhysical<1>(vm,task+offsetof(CTask,cur_menu))[0];
      Check(menu && menu!=adam_menu,
            "Startup terminal did not get a private editor menu");
      VerifyEditorMenu(vm,menu,heaps[1],task);
    }
    code_used += task_allocation[1];
    code.alloced += task_code.alloced;
    code.ranges.insert(code.ranges.end(), task_code.ranges.begin(),
                       task_code.ranges.end());
    if (pool) {
      auto data_hc = ReadAllocation(vm,heaps[1]);
      auto task_data = VerifyHeap(vm, heaps[1], pool, task);
      Check(data_hc[0] == expected_data_hc &&
                task_data.alloced > 256 * 1024,
            "Invalid startup task data heap usage");
      // MenuNewSub frees each compiled argument. MAllocSmallChunk keeps
      // the first 16 pages for the terminal's next code allocation.
      const uint64_t menu_bytes=terminal_menu ? 16*page : 0;
      Check(!task_code.used && task_code.alloced==menu_bytes,
            "Unexpected code heap usage after startup menu parsing");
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
    if (data.used != data_used)
      throw std::runtime_error("Adam data heap used " + std::to_string(data.used) +
                               " bytes, expected " + std::to_string(data_used));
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
                            uint64_t heap,
                            const std::string &registers,
                            const std::string &output, CBootPhase phase,
                            bool mounted,const CCompilerState &compiler,const CBootSymbols &symbols)
{
  const bool desktop=phase==CBootPhase::Desktop;
  constexpr uint64_t fixed = 0x100000, adam = fixed + 0x300;
  const auto boot_cpu = BootCPU(vm);
  auto global=[&](const char *name) { return ReadPhysical<1>(vm,symbols.exports.at(name))[0]; };
  Check(bool(global("sys_run_level")&RLF_DOC)==desktop &&
        bool(global("sys_clip_doc"))==desktop &&
        global("fp_doc_put")== (desktop ? symbols.exports.at("DocPut") : 0) &&
        global("fp_getstr2")==symbols.exports.at(desktop ? "DocGetStr2" : "SysGetStr2"),
        "DolDoc callbacks, clipboard or run level disagree with the startup phase");
  Check(global("SYS_CPU_STRUCTS") == boot_cpu,
        "The AP startup table differs from Adam's CPU record");
  uint64_t e801 = ReadPhysical<1>(vm, 0x7C40, 'h')[0];
  uint64_t ram_end = fixed + e801 * 1024;
  Check(heap < ram_end, "Code pool starts beyond E801 RAM");
  uint64_t top = ram_end - 0x4400;
  const auto e820 = ReadE820(vm);
  uint64_t range_bytes = VerifyDeviceRanges(vm, output, e820);
  uint64_t owner = ReadPhysical<1>(vm, adam + 0x28)[0];
  uint64_t graphics = 0, music = 0, winmgr_slot = 0, disk = 0, key_device = 0, god = 0;
  std::vector<CNativeSourceMap> maps;
  const CBootMaps no_maps;
  uint64_t symbol_used =
      VerifyKernelSymbols(vm,top+sizeof(CMemBlk)+sizeof(CMemUsed),symbols,output, owner, graphics, music, winmgr_slot,
                          disk, key_device, god, compiler, desktop,
                          symbols.exports.at("DefineLstLoad"),
                          desktop ? media.native_maps : no_maps,
                          maps);
  const uint64_t key_device_used =
      VerifyKeyDevHeap(vm, key_device, owner, desktop,symbols);
  uint64_t winmgr = ReadPhysical<1>(vm, winmgr_slot)[0];
  uint64_t left = 0, right = 0, pane = 0;
  if (desktop) {
    Check(winmgr && winmgr != adam, "Missing window manager task");
    Check(ValidTaskStack(winmgr,MEM_DFT_STK,[&](uint64_t addr) {
      return ReadPhysical<1>(vm,addr)[0];
    }),"Window manager stack does not occupy its data heap block");
    pane=ReadPhysical<1>(vm,symbols.exports.at("ac")+offsetof(CAutoCompleteGlbls,task))[0];
    Check(pane && ReadPhysical<1>(vm,pane)[0]==pane,"Missing AutoComplete task");
    left = ReadPhysical<1>(vm, pane + 0x88)[0];
    right = ReadPhysical<1>(vm, adam + 0x80)[0];
    Check(ReadPhysical<1>(vm, winmgr)[0] == winmgr &&
              ReadPhysical<3>(vm, winmgr + 0x78) ==
                  std::array<uint64_t, 3>{adam, adam, pane} &&
              ReadPhysical<3>(vm,pane+0x78)==std::array<uint64_t,3>{adam,winmgr,left} &&
              ReadPhysical<1>(vm, adam + 0x88)[0] == winmgr &&
              ReadPhysical<1>(vm, winmgr + 0x1B8)[0] > 0,
          "Broken window manager task queue");
    Check(left && right && left != right &&
              ReadPhysical<1>(vm,symbols.exports.at("sys_focus_task"))[0]==left &&
              ReadPhysical<3>(vm, left + 0x78) ==
                  std::array<uint64_t, 3>{adam, pane, right} &&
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
  // Positive F64 values sort by their bits. Use the stock WinCalcIdles
  // endpoints captured by WindowOverlaysProbe.HC, including HolyC rounding.
  constexpr uint64_t idle_min = 0x3F847AE147AE147C, idle_max = 0x3FEFAE147AE147B0;
  Check(idle_min <= cpu[5] && cpu[5] <= (desktop ? idle_max : idle_min),
        "Invalid bootstrap CPU idle factor");
  uint64_t idle = cpu[8];
  auto idle_task = ReadPhysical<4>(vm, idle);
  Check(idle_task[0] == idle && static_cast<uint32_t>(idle_task[1]) == 0x536B7354 &&
            static_cast<uint32_t>(idle_task[3]) == 8 &&
            ReadPhysical<3>(vm, idle + 0x78) == std::array<uint64_t, 3>{adam, idle, idle} &&
            ReadPhysical<1>(vm, idle + offsetof(CTask, gs))[0] == boot_cpu,
        "Invalid idle task record");
  VerifyPools(vm, heap, ram_end, output, range_bytes, symbol_used,
              key_device_used, e820, idle, graphics, music, disk, winmgr, left, right,
              pane, god, desktop, compiler, symbols, maps, media);

  constexpr uint64_t task_alloced = 0x44800;
  uint64_t used_block = ram_end - task_alloced;
  uint64_t stk = used_block+sizeof(CMemBlk)+sizeof(CMemUsed);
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
    Check(idle_stk > sizeof(CMemUsed), "Missing idle task stack");
    const auto idle_header = ReadPhysical<3>(vm, idle_stk);
    const auto allocation = ReadAllocation(vm,idle_stk);
    const auto data_heap = ReadPhysical<1>(vm, idle + 0x28)[0];
    Check(idle_header[0] == 0 && idle_header[1] >= 0x40000 &&
              idle_header[2] == 0 &&
              allocation == std::array<uint64_t, 2>{data_heap, idle_header[1]+sizeof(CTaskStk)+sizeof(CMemUsed)} &&
              rsp == idle_stk + 24 + idle_header[1],
          "Halted CPU is not on the idle task's stack");
  } else
    Check(rsp > stk + 24 && rsp <= top, "Kernel is not running on Adam's stack");

  const auto cur_dir = ReadPhysical<1>(vm, adam + 0x70)[0];
  uint64_t fpu = ram_end - 0x210, hash = ram_end - (sizeof(CFPU)+24+sizeof(CMemUsed)+sizeof(CHashTable));
  Check(bool(ReadPhysical<1>(vm,adam+offsetof(CTask,cur_dv))[0])==mounted &&
        bool(ReadPhysical<1>(vm,disk+offsetof(CBlkDevGlbls,home_dir))[0])==mounted,
        "Adam's drive or home directory disagrees with the boot mount");
  const std::string_view dir_name=!mounted ? "/Home" : desktop ? "/Adam" :
      phase==CBootPhase::AdamSourceFailed ? "/" : "/Compiler";
  Check(cur_dir && (mounted || cur_dir==hash-sizeof(CMemUsed)-8) && ReadGuestName(vm,cur_dir)==dir_name,
        "Invalid Adam working directory");
  VerifyCompilerAllocation(vm,cur_dir,mounted ? owner : fixed+0x1188,dir_name.size()+1);
  Check(ReadPhysical<1>(vm, adam + 0x1B0)[0] == fpu &&
            ReadPhysical<1>(vm, fpu, 'h')[0] == 0x37F,
        "Invalid Adam FPU image");
  const auto adam_hash = ReadPhysical<1>(vm, adam + 0x3D0)[0];
  const auto dictionary = compiler.initialized ?
      ReadPhysical<1>(vm, symbols.exports.at("cmp"))[0] : 0;
  Check(adam_hash==hash &&
            ReadPhysical<4>(vm, hash) ==
                std::array<uint64_t, 4>{dictionary, 1023, 0, top+sizeof(CMemBlk)+sizeof(CMemUsed)},
        "Invalid Adam hash table");

  auto idle_hash = ReadPhysical<1>(vm, idle + 0x3D0)[0];
  Check(ReadPhysical<1>(vm, idle_hash)[0] == adam_hash,
        "Idle task does not inherit Adam's hash table");
  std::vector<uint64_t> slots;
  for (auto cached = ReadPhysical<1>(vm, owner + 0x98)[0]; cached;) {
    Check(!(cached & 7) &&
              std::find(slots.begin(), slots.end(), cached) == slots.end(),
          "Invalid cached 56-byte heap slot chain");
    auto slot = ReadPhysical<2>(vm,cached+offsetof(CMemUnused,next));
    Check(slot[1] == 56, "Invalid cached 56-byte heap slot size");
    slots.push_back(cached);
    cached = slot[0];
  }
}
