#pragma once

constexpr std::string_view adam_doc_defines[]{
    "DD_BOOT_HIGH_LOC_DVD", "DD_BOOT_HIGH_LOC_DVD_END", "DD_BOOT_HIGH_LOC_HD",
    "DD_BOOT_HIGH_LOC_MHD", "DD_BOOT_HIGH_LOC_MHD2",
    "DD_OS_NAME_VERSION", "DD_TEMPLEOS_AGE", "DD_TEMPLEOS_LOC", "DD_KERNEL", "DD_KERNEL_END",
    "DD_MP_VECT", "DD_MP_VECT_END", "DD_SYS_FIXED_AREA_BASE", "DD_SYS_FIXED_AREA_END",
    "DD_MEM_HEAP_BASE", "DD_MEM_HEAP_LIMIT", "DD_MEM_MIN_MEG", "DD_UNCACHED_ALIAS",
    "DD_PHYSICAL_SPACE_END", "DD_MAPPED_SPACE_END", "DD_JIFFY_HZ"};
constexpr bool DocDefineValue(std::string_view name,std::string_view value)
{
  if (name=="DD_OS_NAME_VERSION") return value=="TempleOS V5.03";
  if (name=="DD_BOOT_HIGH_LOC_DVD") return value=="00096600";
  if (name=="DD_BOOT_HIGH_LOC_DVD_END") return value=="00096FFF";
  if (name=="DD_BOOT_HIGH_LOC_HD" || name=="DD_BOOT_HIGH_LOC_MHD")
    return value=="00096C00";
  if (name=="DD_BOOT_HIGH_LOC_MHD2") return value=="00096A00";
  return !value.empty();
}
constexpr std::pair<std::string_view,std::string_view> boot_path_defines[]{
    {"KERNEL_BIN_C", R"("Kernel.BIN.C")"},
    {"BOOT_DIR", R"("/0000Boot")"},
    {"BOOT_DIR_KERNEL_BIN_C", R"(BOOT_DIR "/0000" KERNEL_BIN_C)"},
    {"BOOT_DIR_BOOTMHD2_BIN_C", R"(BOOT_DIR "/BootMHD2.BIN.C")"},
    {"BOOT_DIR_OLDMBR_BIN_C", R"(BOOT_DIR "/OldMBR.BIN.C")"}};

namespace KernelDefines {
struct CHeader {
  std::set<std::string> linked,records,characters,blocks;

  void CheckSource(const auto &lines,const std::string &name,const std::string &link,
                   const std::string &help,const std::string &value,
                   const std::array<uint64_t,11> &def);

  void Definition(const auto &lines,const std::string &name,const std::string &link,
                  const std::string &help,const std::string &value)
  {
    const auto number=std::stoul(link.substr(link.rfind(',')+1));
    const auto &[line,index]=lines.at(number-1);
    const auto key=line.find_first_not_of(" \t",7);
    const auto end=line.find_first_of(" \t",key);
    auto data=line.substr(line.find_first_not_of(" \t",end));
    for (size_t i=number;data.ends_with('\\');i++) {
      data.pop_back();
      data+=lines.at(i).first;
    }
    if (auto comment=data.find("//");comment!=std::string::npos)
      data.resize(comment);
    if (name=="FILEMASK_SRC") {
      Check(data==R"("*.HC*;*.HH*;*.IN*;*.PRJ*")","Unexpected reference source mask");
      data.insert(data.size()-1,";*.UCPP;*.UHPP;*.UCPP.Z;*.UHPP.Z");
    }
    Check(line.starts_with("#define") && line.substr(key,end-key)==name &&
              help==index && value==data && linked.insert(name).second,
          ("Invalid definition "+name+" at "+link).c_str());
  }

  void Record(CMonitor &vm,const std::string &name,const auto &cls)
  {
    constexpr struct {
      const char *name,*index;
      unsigned line,size;
    } types[]{
      {"CPatchTableAbsAddr","Compiler/Internal",395,10},
      {"CAP16BitInit","Processor",545,14},
      {"CFAT32DirEntry","File/Low Level",2392,32},
      {"CFAT32DirEntryLong","File/Low Level",2408,32},
      {"CATAPITrack","File/Low Level",2433,48},
    };
    for (const auto &type:types)
      if (name==type.name)
        Check(uint32_t(cls[2])==HTT_CLASS && cls[8]==type.size &&
                  ReadGuestName(vm,cls[3])=="FL:::/Kernel/KernelA.HH,"+std::to_string(type.line) &&
                  ReadGuestName(vm,cls[4])==type.index && records.insert(name).second,
              ("Invalid kernel record "+name).c_str());
  }

  size_t VerifyNames(const auto &lines) const
  {
    size_t count=0;
    for (const auto &[line,index]:lines) {
      if (!line.starts_with("#define"))
        continue;
      std::istringstream in(line);
      std::string directive,name;
      in>>directive>>name;
      // Two quoted headings in KernelA.HH follow #define without an identifier.
      if (name.starts_with('"'))
        continue;
      Check(linked.contains(name),("Missing header definition "+name).c_str());
      count++;
    }
    return count;
  }

  void Verify(const auto &kernel,const auto &compiler) const
  {
    Check(VerifyNames(kernel)==1566 && VerifyNames(compiler)==341 &&
              linked.size()==1907 && records.size()==5,
          "Incomplete kernel or compiler header coverage");
    std::cout<<"Verified "<<linked.size()<<" KernelA.HH and CompilerA.HH definitions and source links\n";
  }
};

inline constexpr struct {
  const char *name,*value;
  unsigned line;
} block_pool[]{
  {"MBS_USED_SIGNATURE_VAL","'MBUs'",2812},
  {"MBS_UNUSED_SIGNATURE_VAL","'MBUn'",2813},
  {"MRT_UNUSED","0",2820},
  {"MRT_RAM","1",2821},
  {"MRT_DEV","2",2822},
  {"MEM_PAG_BITS","9",2832},
  {"MEM_PAG_SIZE","(1<<MEM_PAG_BITS)",2833},
  {"MEM_HEAP_HASH_SIZE","1024",2834},
  {"MEM_FREE_PAG_HASH_SIZE","0x100",2835},
  {"MEM_EXTRA_HASH2_PAGS","2",2838},
  {"MEM_ADAM_STK","(MEM_PAG_SIZE*512) ",2840},
  {"MEM_SETH_STK","(MEM_PAG_SIZE*512)",2841},
  {"MEM_INTERRUPT_STK","(MEM_PAG_SIZE*512)",2842},
  {"MEM_DFT_STK","(MEM_PAG_SIZE*512)",2843},
  {"TASK_HASH_TABLE_SIZE","(1<<10)",2845},
  {"BPlf_LOCKED","0",2848},
};

inline void CheckBlock(const std::string &name,const std::string &link,
                       const std::string &value,std::set<std::string> &block_defines)
{
  for (const auto &entry:block_pool)
    if (name==entry.name) {
      Check(link=="FL:::/Kernel/KernelA.HH,"+std::to_string(entry.line) &&
                value==entry.value && block_defines.insert(name).second,
            ("Invalid block pool definition "+name).c_str());
      return;
    }
  Check(false,"Unknown block pool definition");
}

inline void CheckCharacter(const auto &lines,const std::string &link,
                           const std::string &name,const std::string &help,
                           const std::string &data)
{
  const auto number=std::stoul(link.substr(link.rfind(',')+1));
  const auto &[line,index]=lines.at(number-1);
  std::istringstream source(line);
  std::string directive,key,value;
  source>>directive>>key>>value;
  const auto expected=name.starts_with("KBD_") ? "Keyboard Devices;Char/Input;StdIn" :
                      name=="KDF_HAS_DESCS" ? "Keyboard Devices/System" : "Char";
  Check(directive=="#define" && key==name && value==data && index==expected && index==help,
        ("Invalid character or keyboard definition "+name).c_str());
}

inline void CHeader::CheckSource(const auto &lines,const std::string &name,
                                 const std::string &link,const std::string &help,
                                 const std::string &value,const std::array<uint64_t,11> &def)
{
  const bool published=name=="GR_WIDTH" || name=="GR_HEIGHT";
  Check(uint32_t(def[2])==(HTT_DEFINE_STR|(published ? HTF_PUBLIC : 0)) &&
            !def[9] && def[10]==UINT64_MAX,("Invalid header definition record "+name).c_str());
  if (name.starts_with("CH_") || name.starts_with("SC_") ||
      name.starts_with("SCf_") || name.starts_with("SCF_") ||
      name=="KBD_PORT" || name=="KBD_CTRL" || name=="KDF_HAS_DESCS") {
    CheckCharacter(lines,link,name,help,value);
    Check(characters.insert(name).second,
          ("Invalid character or keyboard definition "+name).c_str());
  } else if (help=="Memory/BlkPool")
    CheckBlock(name,link,value,blocks);
  Definition(lines,name,link,help,value);
}
}
