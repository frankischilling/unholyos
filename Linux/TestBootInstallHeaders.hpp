#pragma once

#include "TestBootJobHeaders.hpp"

namespace BootHeaders {
constexpr char root[]="FL:::/Adam/Opt/Boot/";
constexpr JobHeaders::CBinding bindings[]{
    {"BootDVDIns","BootDVDIns.HC,21","Install",FF_RET1,1,true},
    {"BootHDIns","BootHDIns.HC,18","Install",FF_RET1,1,true},
    {"BootMHDOldRead","BootMHDIns.HC,15","Install",FF_RET1,2,true},
    {"BootMHDOldWrite","BootMHDIns.HC,37","Install",FF_RET1,2,true},
    {"BootMHDZero","BootMHDIns.HC,52","Install",FF_RET1,1,true},
    {"BootMHDIns","BootMHDIns.HC,69","Install",FF_RET1,2,true},
    {"BootRAM","BootRAM.HC,33","Boot",FF_RET1,1,true},
};

struct CDefinition {
  const char *name,*source,*value;
};
constexpr char high[]="((BOOT_RAM_LIMIT-\t\t\t\t(BOOT_STK_SIZE+MODULE_SIZE))>>4)";
constexpr CDefinition definitions[]{
    {"BOOT_HIGH_LOC_DVD","BootDVD.HC,1",
     "((BOOT_RAM_LIMIT-\t\t\t\t(BOOT_STK_SIZE+DVD_BOOT_LOADER_SIZE))>>4)"},
    {"KERNEL_BIN_C","BootHDIns.HC,8","\"Kernel.BIN.C\""},
    {"KERNEL_BIN_C","BootDVDIns.HC,9","\"Kernel.BIN.C\""},
    {"BOOT_DIR","BootMHDIns.HC,9","\"/0000Boot\""},
    {"BOOT_DIR","BootDVDIns.HC,10","\"/0000Boot\""},
    {"BOOT_DIR_KERNEL_BIN_C","BootDVDIns.HC,11","BOOT_DIR \"/0000\" KERNEL_BIN_C"},
    {"MODULE_SIZE","BootMHD2.HC,1","2*BLK_SIZE"},
    {"MODULE_SIZE","BootMHD.HC,1","1*BLK_SIZE"},
    {"MODULE_SIZE","BootHD.HC,1","1*BLK_SIZE"},
    {"BOOT_HIGH_LOC_HD","BootHD.HC,2",high},
    {"BOOT_HIGH_LOC_MHD","BootMHD.HC,2",high},
    {"BOOT_HIGH_LOC_MHD2","BootMHD2.HC,2",high},
    {"BHD_START","BootHD.HC,12","(BHD_CODE-offset(CFAT32Boot.code))"},
    {"BOOT_DIR_BOOTMHD2_BIN_C","BootMHDIns.HC,11","BOOT_DIR \"/BootMHD2.BIN.C\""},
    {"BOOT_DIR_OLDMBR_BIN_C","BootMHDIns.HC,13","BOOT_DIR \"/OldMBR.BIN.C\""},
};

struct CInstall {
  std::set<std::string> functions,seen;
  std::map<std::string,uint64_t> labels;
  uint64_t hd_make=0,dvd_make=0;

  bool Define(CMonitor &vm,const std::string &name,const std::array<uint64_t,11> &def)
  {
    for (auto &e:definitions)
      if (name==e.name && !seen.contains(e.source)) {
        Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
                  def[3] && ReadGuestName(vm,def[3])==root+std::string(e.source) &&
                  (name=="BOOT_HIGH_LOC_DVD" ? !def[4] : def[4] && ReadGuestName(vm,def[4])=="Install") &&
                  def[8] && ReadGuestName(vm,def[8])==e.value,
              ("Invalid boot definition "+name+" in "+e.source).c_str());
        seen.insert(e.source);
        return true;
      }
    return false;
  }

  void MakeAll(CMonitor &vm,const std::array<uint64_t,21> &fun)
  {
    const char *source=hd_make?"BootDVDIns.HC,13":"BootHDIns.HC,10";
    Check(uint32_t(fun[2])==HTT_FUN && fun[3] && ReadGuestName(vm,fun[3])==root+std::string(source) &&
              fun[4] && ReadGuestName(vm,fun[4])=="Install" && !fun[5] && !fun[6] &&
              !(fun[10]>>48) && !fun[17] && fun[19] && !dvd_make && fun[19]!=hd_make,
          "Invalid MakeAll declaration or lookup order");
    (hd_make?dvd_make:hd_make)=fun[19];
  }

  void Label(const std::string &name,const std::string &link,const std::array<uint64_t,9> &symbol)
  {
    static const std::map<std::string,std::string> lines{
        {"BDVD_START","BootDVD.HC,11"},
        {"BDVD_BLK_LO","BootDVD.HC,57"},
        {"BDVD_BLK_HI","BootDVD.HC,58"},
        {"BDVD_BLK_CNT","BootDVD.HC,59"},
        {"BDVD_SHIFT_BLKS","BootDVD.HC,60"},
        {"BDVD_PROGRESS_STEP","BootDVD.HC,61"},
        {"BDVD_PROGRESS_VAL","BootDVD.HC,62"},
        {"BDVD_PUT_CHAR","BootDVD.HC,64"},
        {"BDVD_RET","BootDVD.HC,69"},
        {"BDVD_PUTS","BootDVD.HC,71"},
        {"BDVD_MAIN","BootDVD.HC,78"},
        {"BDVD_END","BootDVD.HC,186"},
        {"BHD_CODE","BootHD.HC,10"},
        {"BHD_BLK_CNT","BootHD.HC,48"},
        {"BHD_DAP_BLK","BootHD.HC,53"},
        {"BHD_END","BootHD.HC,91"},
        {"BMHD_START","BootMHD.HC,10"},
        {"BMHD_CODE","BootMHD.HC,11"},
        {"BMHD_BLK_CNT","BootMHD.HC,62"},
        {"BMHD_DAP_BLK","BootMHD.HC,67"},
        {"BMHD_END","BootMHD.HC,105"},
        {"BMHD2_START","BootMHD2.HC,10"},
        {"BMHD2_BOOT_MSG","BootMHD2.HC,33"},
        {"BMHD2_BLK_ARRAY","BootMHD2.HC,38"},
        {"BMHD2_DAP_BLK","BootMHD2.HC,42"},
        {"BMHD2_PUT_CHAR","BootMHD2.HC,46"},
        {"BMHD2_RET","BootMHD2.HC,51"},
        {"BMHD2_PUTS","BootMHD2.HC,53"},
        {"BMHD2_END","BootMHD2.HC,120"},
    };
    Check(uint32_t(symbol[2])==(HTT_EXPORT_SYS_SYM|HTF_IMM) && lines.contains(name) &&
              link==root+lines.at(name) &&
              !symbol[4] && !symbol[5] && !symbol[6] && !symbol[7] && symbol[8] &&
              labels.emplace(name,symbol[8]).second,("Invalid boot label "+name).c_str());
  }

  void Verify()
  {
    Check(functions.size()==std::size(bindings) && seen.size()==std::size(definitions) &&
              hd_make && dvd_make && labels.size()==29,"Missing boot installer records");
    const auto code=labels.at("BHD_CODE"),count=labels.at("BHD_BLK_CNT"),
               lba=labels.at("BHD_DAP_BLK"),end=labels.at("BHD_END");
    Check(code<count && count+2<=lba && lba+8<=end && end-code<=sizeof(CFAT32Boot::code),
          "Invalid boot code extent");
  }
};
}
