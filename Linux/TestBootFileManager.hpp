#pragma once

#include "TestBootJobHeaders.hpp"

// Definition lines in Terry A. Davis's Adam/ABlkDev/FileMgr.HC.
namespace FileManagerHeaders {
constexpr char index[]="File/Cmd Line (Typically);Cmd Line (Typically)";
constexpr char source[]="FL:::/Doc/Source/Adam/ABlkDev/FileMgr.HC.Z,";
constexpr JobHeaders::CBinding functions[]{
    {"DirFileDoc","FileMgr.HC.Z,2","DolDoc/Output;StdOut/DolDoc",FF_RET1,2,false},
    {"FMCollectUncollapsedLst","FileMgr.HC.Z,31",index,FF_RET1,1,false},
    {"FMMarkUncollapsed","FileMgr.HC.Z,52",index,FF_RET1,4,false},
    {"FMDelUncollapsedLst","FileMgr.HC.Z,104",index,FF_RET1,1,false},
    {"FMRebuildDocDrv","FileMgr.HC.Z,115",index,FF_RET1,4,false},
    {"FMRebuildDoc","FileMgr.HC.Z,147",index,FF_RET1,3,false},
    {"FMRename","FileMgr.HC.Z,245",index,FF_RET1,1,false},
    {"FMMkDir","FileMgr.HC.Z,278",index,FF_RET1,1,false},
    {"FMDelete","FileMgr.HC.Z,305",index,FF_RET1,1,false},
    {"FMChgDsk","FileMgr.HC.Z,329",index,FF_RET1,1,false},
    {"FMMountISO","FileMgr.HC.Z,346",index,FF_RET1,1,false},
    {"FMUnmount","FileMgr.HC.Z,354",index,FF_RET1,1,false},
    {"FMFmtDrv","FileMgr.HC.Z,372",index,FF_RET1,1,false},
    {"FMMakeISO","FileMgr.HC.Z,394",index,FF_RET1,1,false},
    {"FMBurnISO","FileMgr.HC.Z,413",index,FF_RET1,1,false},
    {"FMCopy","FileMgr.HC.Z,430",index,FF_RET1,1,false},
    {"PopUpFMRight","FileMgr.HC.Z,492",index,FF_RET1,2,false},
    {"FMRightClick","FileMgr.HC.Z,519",index,0,0,false},
    {"FMFinalScrnUpdate","FileMgr.HC.Z,570",index,FF_RET1,1,false},
    {"FileMgr","FileMgr.HC.Z,579",index,FF_RET1,2,true},
};
constexpr struct {
  const char *name;
  int line;
  const char *value;
} definitions[]{
    {"FM_NORMAL",21,"0"},
    {"FM_PICK_FILE",22,"1"},
    {"FM_PICK_DIR",23,"2"},
    {"DEF2_PROCESSED",144,"1"},
    {"DEF2_NOT_INITIALIZED",145,"2"},
    {"FMR_INCLUDE",477,"0"},
    {"FMR_ADAM_INCLUDE",478,"1"},
    {"FMR_DELETE",479,"2"},
    {"FMR_RENAME",480,"3"},
    {"FMR_MKDIR",481,"4"},
    {"FMR_PLAIN",482,"5"},
    {"FMR_PASTE",483,"6"},
    {"FMR_CHG_DSK",484,"7"},
    {"FMR_FORMAT",485,"8"},
    {"FMR_MOUNT_REDSEA_ISO_C",486,"9"},
    {"FMR_UNMOUNT",487,"10"},
    {"FMR_MAKE_REDSEA_ISO_C",488,"11"},
    {"FMR_BURN_ISO",489,"12"},
    {"FMR_HELP",490,"13"},
};
constexpr auto count=std::size(functions)+std::size(definitions)+3;

static void List(CMonitor &vm,bool classes,const std::array<uint64_t,16> &cls,
                 std::set<std::string> &seen)
{
  Check(classes && uint32_t(cls[2])==HTT_CLASS && cls[8]==16 && cls[3] && cls[4] &&
            ReadGuestName(vm,cls[3])==std::string(source)+"25" &&
            ReadGuestName(vm,cls[4])==index && seen.insert("CFMUncollapsedLst").second,
        "Invalid file manager list");
}

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  const bool callback=name=="fp_old_final_scrn_update";
  if (!callback && name!="fm_ms_str")
    return false;
  Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] && ReadGuestName(vm,var[3])==
            source+std::to_string(callback ? 568 : 567) &&
            var[4] && ReadGuestName(vm,var[4])==index && !var[5] &&
            var[6] && ReadGuestName(vm,var[6])==name && var[8]==8 &&
            var[9]==(GVF_ALIAS|GVF_IMPORT|(callback ? GVF_FUN : 0)) &&
            bool(var[11])==callback && var[15]==symbols.exports.at(name) &&
            seen.insert(name).second,("Invalid file manager global "+name).c_str());
  return true;
}

static void Define(const std::string &name,const std::string &link,const std::string &help,
                   const std::string &value,std::set<std::string> &seen)
{
  for (const auto &entry:definitions)
    if (name==entry.name) {
      Check(value==entry.value && link==source+std::to_string(entry.line) &&
                help==index && seen.insert(name).second,("Invalid file manager constant "+name).c_str());
      return;
    }
  Check(false,("Unexpected file manager constant "+name).c_str());
}
}
