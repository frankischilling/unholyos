#pragma once

// KernelB.HH uses the instruction numbers from Terry A. Davis's CompilerA.HH.
namespace ProcessorHeaders {
enum CIndex { CoreReg, PCIData, CpuHeader, CacheData, PageData, TaskReg, ClockReg,
              FocusData, MiscData, ProgressData };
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
};

struct CFunction {
  const char *name;
  unsigned line,argc,opcode;
  CIndex index;
  const char *label;
};

constexpr CFunction functions[]{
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

static bool Source(CMonitor &vm,unsigned line,CIndex section,uint64_t link,uint64_t index)
{
  return link && ReadGuestName(vm,link)=="FL:::/Kernel/KernelB.HH,"+std::to_string(line) &&
         index && ReadGuestName(vm,index)==indexes[section];
}

static bool Match(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,21> &fun,std::set<std::string> &seen)
{
  for (const auto &entry:functions) {
    if (name!=entry.name)
      continue;
    const unsigned flags=(entry.opcode ? FF_INTERNAL : FF__EXTERN)|(entry.argc ? FF_RET1 : 0);
    const uint64_t address=entry.opcode ? entry.opcode : symbols.exports.at(entry.label);
    Check(uint32_t(fun[2])==(HTT_FUN|HTF_PUBLIC) && !fun[5] && !fun[6] &&
              Source(vm,entry.line,entry.index,fun[3],fun[4]) && (fun[10]>>48)==flags &&
              uint32_t(fun[17])==entry.argc && fun[19]==address && seen.insert(name).second,
          ("Invalid processor declaration "+name).c_str());
    return true;
  }
  return false;
}

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:aliases) {
    if (name!=entry.name)
      continue;
    Check(uint32_t(var[2])==(HTT_GLBL_VAR|(entry.published ? HTF_PUBLIC : 0)) &&
              Source(vm,entry.line,entry.index,var[3],var[4]) && !var[5] && !var[6] &&
              var[9]==(GVF_ALIAS|(entry.count ? GVF_ARRAY : 0)) &&
              (!entry.count || (var[12] && ReadPhysical<3>(vm,var[12])[1]==entry.count)) &&
              var[15]==symbols.exports.at(entry.label) && seen.insert(name).second,
          ("Invalid KernelB storage alias "+name).c_str());
    return true;
  }
  return false;
}
}
