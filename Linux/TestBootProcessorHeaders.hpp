#pragma once

// KernelB.HH uses the instruction numbers from Terry A. Davis's CompilerA.HH.
namespace ProcessorHeaders {
enum CIndex { CoreReg, PCIData, CpuHeader, CacheData, PageData, TaskReg, ClockReg,
              FocusData, MiscData, ProgressData,
              Bits, BootData, Calls, ExtTable, Conversion, Length, Circular, PortIO };
constexpr const char *indexes[]{
    "MultiCore;Processor",
    "PCI",
    "Processor",
    "Processor/Cache;Memory/Cache",
    "Processor/Page Tables;Memory/Page Tables",
    "Task;Processor",
    "Time/CPU Cycles",
    "Messages;Windows",
    "Misc",
    "Misc/Progress Bars",
    "Bit",
    "Boot",
    "Call",
    "Call/System Extern Num",
    "Char/Conversion",
    "Char/Operations",
    "Data Types/Circular Queue",
    "I/O;Processor/IO Port",
};

struct CFunction {
  const char *name;
  unsigned line,argc,opcode;
  CIndex index;
  const char *label;
  bool variadic=false;
};

constexpr CFunction functions[]{
    {"Bsf",10,1,0x7E,Bits,nullptr},
    {"Bsr",12,1,0x7F,Bits,nullptr},
    {"Bt",14,2,0x77,Bits,nullptr},
    {"Btc",16,2,0x7A,Bits,nullptr},
    {"Btr",18,2,0x79,Bits,nullptr},
    {"Bts",20,2,0x78,Bits,nullptr},
    {"LBtc",22,2,0x7D,Bits,nullptr},
    {"LBtr",24,2,0x7C,Bits,nullptr},
    {"LBts",26,2,0x7B,Bits,nullptr},
    {"BEqu",28,3,0,Bits,"_BEQU"},
    {"BFieldExtU32",30,3,0,Bits,"_BIT_FIELD_EXT_U32"},
    {"BFieldOrU32",32,3,0,Bits,"_BIT_FIELD_OR_U32"},
    {"LBEqu",34,3,0,Bits,"_LBEQU"},
    {"Call",44,1,0,Calls,"_CALL"},
    {"CallExtStr",46,1,0,Calls,"_CALLEXTSTR",true},
    {"CallInd",49,1,0,Calls,"_CALL_IND",true},
    {"CallExtNum",55,1,0,ExtTable,"_CALLEXTNUM",true},
    {"ToUpper",58,1,0x1E,Conversion,nullptr},
    {"StrLen",61,1,0x84,Length,nullptr},
    {"QueInit",66,1,0x80,Circular,nullptr},
    {"QueIns",68,2,0x81,Circular,nullptr},
    {"QueInsRev",70,2,0x82,Circular,nullptr},
    {"QueRem",72,1,0x83,Circular,nullptr},
    {"InU16",75,1,0x67,PortIO,nullptr},
    {"InU32",76,1,0x68,PortIO,nullptr},
    {"InU8",77,1,0x66,PortIO,nullptr},
    {"OutU16",78,2,0x6A,PortIO,nullptr},
    {"OutU32",79,2,0x6B,PortIO,nullptr},
    {"OutU8",80,2,0x69,PortIO,nullptr},
    {"RepInU16",82,3,0,PortIO,"_REP_IN_U16"},
    {"RepInU32",84,3,0,PortIO,"_REP_IN_U32"},
    {"RepInU8",86,3,0,PortIO,"_REP_IN_U8"},
    {"RepOutU16",88,3,0,PortIO,"_REP_OUT_U16"},
    {"RepOutU32",90,3,0,PortIO,"_REP_OUT_U32"},
    {"RepOutU8",92,3,0,PortIO,"_REP_OUT_U8"},
    {"Gs",245,0,0x17,CoreReg,nullptr},
    {"Carry",251,0,0x6D,CpuHeader,nullptr},
    {"GetRAX",252,0,0x6F,CpuHeader,nullptr},
    {"GetRBP",253,0,0x71,CpuHeader,nullptr},
    {"GetRFlags",254,0,0x6C,CpuHeader,nullptr},
    {"GetRSP",255,0,0x73,CpuHeader,nullptr},
    {"Pop",256,0,0x63,CpuHeader,nullptr},
    {"Push",257,1,0x62,CpuHeader,nullptr},
    {"SetRAX",258,1,0x70,CpuHeader,nullptr},
    {"SetRBP",259,1,0x72,CpuHeader,nullptr},
    {"SetRFlags",260,1,0x6E,CpuHeader,nullptr},
    {"SetRSP",261,1,0x74,CpuHeader,nullptr},
    {"CPUId",263,2,0,CpuHeader,"_CPUID"},
    {"LXchgI64",264,2,0,CpuHeader,"_LXCHG_I64"},
    {"LXchgU16",265,2,0,CpuHeader,"_LXCHG_U16"},
    {"LXchgU32",266,2,0,CpuHeader,"_LXCHG_U32"},
    {"LXchgU8",267,2,0,CpuHeader,"_LXCHG_U8"},
    {"SetMSR",269,2,0,CpuHeader,"_SET_MSR"},
    {"SysHlt",270,0,0,CpuHeader,"_SYS_HLT"},
    {"XchgI64",271,2,0,CpuHeader,"_XCHG_I64"},
    {"XchgU16",272,2,0,CpuHeader,"_XCHG_U16"},
    {"XchgU32",273,2,0,CpuHeader,"_XCHG_U32"},
    {"XchgU8",274,2,0,CpuHeader,"_XCHG_U8"},
    {"CLFlush",278,1,0x64,CacheData,nullptr},
    {"InvlPg",284,1,0x65,PageData,nullptr},
    {"Fs",288,0,0x15,TaskReg,nullptr},
    {"GetTSC",292,0,0x76,ClockReg,nullptr},
};

struct CAlias {
  const char *name,*label;
  unsigned line;
  CIndex index;
  bool published;
  unsigned count=0;
};

constexpr CAlias aliases[]{
    {"mem_boot_base","MEM_BOOT_BASE",37,BootData,false},
    {"sys_boot_blk","SYS_BOOT_BLK",38,BootData,false},
    {"sys_boot_patch_table_base","SYS_BOOT_PATCH_TABLE_BASE",39,BootData,false},
    {"sys_boot_src","SYS_BOOT_SRC",40,BootData,false},
    {"sys_run_level","SYS_RUN_LEVEL",41,BootData,false},
    {"ext","SYS_EXTERN_TABLE",53,ExtTable,true},
    {"sys_focus_task","SYS_FOCUS_TASK",200,FocusData,true},
    {"sys_compile_time","SYS_COMPILE_TIME",204,MiscData,true},
    {"sys_ctrl_alt_flags","SYS_CTRL_ALT_FLAGS",206,MiscData,false,1},
    {"progress1","SYS_PROGRESS1",209,ProgressData,true},
    {"progress1_desc","SYS_PROGRESS1_DESC",211,ProgressData,true,PROGRESS_DESC_LEN},
    {"progress1_max","SYS_PROGRESS1_MAX",212,ProgressData,true},
    {"progress1_t0","SYS_PROGRESS1_T0",213,ProgressData,true},
    {"progress1_tf","SYS_PROGRESS1_TF",214,ProgressData,true},
    {"progress2","SYS_PROGRESS2",215,ProgressData,true},
    {"progress2_desc","SYS_PROGRESS2_DESC",217,ProgressData,true,PROGRESS_DESC_LEN},
    {"progress2_max","SYS_PROGRESS2_MAX",218,ProgressData,true},
    {"progress2_t0","SYS_PROGRESS2_T0",219,ProgressData,true},
    {"progress2_tf","SYS_PROGRESS2_TF",220,ProgressData,true},
    {"progress3","SYS_PROGRESS3",221,ProgressData,true},
    {"progress3_desc","SYS_PROGRESS3_DESC",223,ProgressData,true,PROGRESS_DESC_LEN},
    {"progress3_max","SYS_PROGRESS3_MAX",224,ProgressData,true},
    {"progress3_t0","SYS_PROGRESS3_T0",225,ProgressData,true},
    {"progress3_tf","SYS_PROGRESS3_TF",226,ProgressData,true},
    {"progress4","SYS_PROGRESS4",227,ProgressData,true},
    {"progress4_desc","SYS_PROGRESS4_DESC",229,ProgressData,true,PROGRESS_DESC_LEN},
    {"progress4_max","SYS_PROGRESS4_MAX",230,ProgressData,true},
    {"progress4_t0","SYS_PROGRESS4_T0",231,ProgressData,true},
    {"progress4_tf","SYS_PROGRESS4_TF",232,ProgressData,true},
    {"sys_progresses","SYS_PROGRESSES",234,ProgressData,true,PROGRESS_BARS_NUM},
    {"sys_pci_busses","SYS_PCI_BUSES",248,PCIData,true},
    {"sys_gdt","SYS_GDT",275,CpuHeader,false},
    {"sys_cache_line_width","SYS_CACHE_LINE_WIDTH",280,CacheData,true},
    {"mem_page_size","MEM_PAGE_SIZE",285,PageData,true},
};

constexpr char pci_root[]="Kernel/PCIBIOS.HC.Z";
constexpr char dev_root[]="Adam/DevInfo.HC";
constexpr char reports[]="PCI;Processor;Devices;Info";
constexpr char far_call[]="Call/FarCall32";
constexpr struct {
  const char *name,*file;
  unsigned line,argc;
  const char *index;
  bool published=true;
} devices[]{
    {"PCILookUpSingle",dev_root,55,5,reports,false},
    {"PCILookUpDevs",dev_root,121,0,reports,false},
    {"PCIRep",dev_root,152,0,reports},
    {"MemBIOSRep",dev_root,172,0,"Info;Memory/Info"},
    {"MemPageRep",dev_root,205,0,"Info;Memory/Info"},
    {"FarCall32",pci_root,161,1,far_call},
    {"PCIReadU8",pci_root,163,4,"PCI"},
    {"PCIReadU16",pci_root,182,4,"PCI"},
    {"PCIReadU32",pci_root,201,4,"PCI"},
    {"PCIWriteU8",pci_root,220,5,"PCI"},
    {"PCIWriteU16",pci_root,235,5,"PCI"},
    {"PCIWriteU32",pci_root,250,5,"PCI"},
    {"PCIClassFind",pci_root,265,2,"PCI"},
};

constexpr struct {
  const char *name,*file;
  unsigned line;
  const char *index;
} registers[]{
    {"c32_eax",pci_root,152,far_call},
    {"c32_ebx",pci_root,153,far_call},
    {"c32_ecx",pci_root,154,far_call},
    {"c32_edx",pci_root,155,far_call},
    {"c32_esi",pci_root,156,far_call},
    {"c32_edi",pci_root,157,far_call},
    {"c32_eflags",pci_root,158,far_call},
    {"sys_pci_services",pci_root,159,"PCI"},
    {"sys_PCIBIOS_service_dir","Kernel/KernelC.HH",654,"PCI"},
};

constexpr size_t binding_count=std::size(functions)+std::size(aliases)+
                               std::size(devices)+std::size(registers)+1;

static void DeviceFile(const std::array<uint64_t,11> &def,const std::string &link,
                       const std::string &help,const std::string &value,std::set<std::string> &seen)
{
  Check(link=="FL:::/Adam/DevInfo.HC,6" && help==reports && value=="\"::/Misc/PCIDevices.DD.Z\"" &&
            uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
            seen.insert("PCI_DEV_FILE").second,"Invalid PCI device file definition");
}

static bool DeviceSource(CMonitor &vm,const CBootSymbols &symbols,unsigned flags,
                         const auto &entry,uint64_t link,uint64_t index)
{
  const auto path="FL:::/"+std::string(entry.file)+","+std::to_string(entry.line);
  return link && ReadGuestName(vm,link)==symbols.HeaderLink(entry.name,flags,path) &&
         index && ReadGuestName(vm,index)==entry.index;
}

static bool Source(CMonitor &vm,const CBootSymbols &symbols,unsigned flags,
                   const auto &entry,uint64_t link,uint64_t index)
{
  const auto path="FL:::/Kernel/KernelB.HH,"+std::to_string(entry.line);
  return link && ReadGuestName(vm,link)==symbols.HeaderLink(entry.name,flags,path) &&
         index && ReadGuestName(vm,index)==indexes[entry.index];
}

static bool Match(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,21> &fun,std::set<std::string> &seen)
{
  for (const auto &entry:devices) {
    if (name!=entry.name)
      continue;
    const bool far=name=="FarCall32";
    const unsigned flags=(entry.argc ? FF_RET1 : 0)|(far ? FF__EXTERN : 0);
    Check(uint32_t(fun[2])==(HTT_FUN|(entry.published ? HTF_PUBLIC : 0)) && !fun[5] &&
              !fun[6] &&
              DeviceSource(vm,symbols,flags,entry,fun[3],fun[4]) && (fun[10]>>48)==flags &&
              uint32_t(fun[17])==entry.argc && fun[19]==symbols.exports.at(name) &&
              seen.insert(name).second,("Invalid device function "+name).c_str());
    return true;
  }
  for (const auto &entry:functions) {
    if (name!=entry.name)
      continue;
    const unsigned flags=(entry.opcode ? FF_INTERNAL : FF__EXTERN) |
                         (entry.variadic ? FF_DOT_DOT_DOT : entry.argc ? FF_RET1 : 0);
    const uint64_t address=entry.opcode ? entry.opcode : symbols.exports.at(entry.label);
    Check(uint32_t(fun[2])==(HTT_FUN|HTF_PUBLIC) && !fun[5] && !fun[6] &&
              Source(vm,symbols,flags,entry,fun[3],fun[4]) && (fun[10]>>48)==flags &&
              uint32_t(fun[17])==entry.argc && fun[19]==address && seen.insert(name).second,
          ("Invalid processor declaration "+name).c_str());
    return true;
  }
  return false;
}

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:registers) {
    if (name!=entry.name)
      continue;
    Check(uint32_t(var[2])==(HTT_GLBL_VAR|HTF_PUBLIC) && DeviceSource(vm,symbols,0,entry,var[3],var[4]) &&
              !var[5] && !var[6] && var[8]==4 && var[9]==GVF_ALIAS &&
              var[15]==symbols.exports.at(name) && seen.insert(name).second,
          ("Invalid PCI register alias "+name).c_str());
    return true;
  }
  for (const auto &entry:aliases) {
    if (name!=entry.name)
      continue;
    Check(uint32_t(var[2])==(HTT_GLBL_VAR|(entry.published ? HTF_PUBLIC : 0)) &&
              Source(vm,symbols,0,entry,var[3],var[4]) && !var[5] && !var[6] &&
              var[9]==(GVF_ALIAS|(entry.count ? GVF_ARRAY : 0)|(name=="ext" ? GVF_FUN : 0)) &&
              bool(var[11])==(name=="ext") &&
              (!entry.count || (var[12] && ReadPhysical<3>(vm,var[12])[1]==entry.count)) &&
              var[15]==symbols.exports.at(entry.label) && seen.insert(name).second,
          ("Invalid KernelB storage alias "+name).c_str());
    return true;
  }
  return false;
}
}
