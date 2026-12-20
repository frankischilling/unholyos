#pragma once

#include "TestBootJobHeaders.hpp"

// Terry A. Davis's Adam/DolDoc/DocMacro.HC.
namespace MacroHeaders {
constexpr char source[]="FL:::/Doc/Source/Adam/DolDoc/DocMacro.HC.Z,";
constexpr char index[]="DolDoc/Misc";
constexpr JobHeaders::CBinding functions[]{
    {"SysMacroStripKey","DocMacro.HC.Z,8",index,FF_RET1,3,false},
    {"Cmd2MT","DocMacro.HC.Z,36",index,FF_RET1,1,false},
    {"SysMacro2Str","DocMacro.HC.Z,53",index,FF_RET1,1,false},
    {"PlaySysMacro","DocMacro.HC.Z,105",index,FF_RET1,1,false},
    {"EdInsCapturedMacro","DocMacro.HC.Z,122",index,0,0,false},
    {"PopUpMacroMenu","DocMacro.HC.Z,138",index,0,0,false},
    {"MacroTask","DocMacro.HC.Z,176",index,FF_RET1,1,false},
    {"EdMacroUtil","DocMacro.HC.Z,207",index,0,0,false},
};
constexpr struct {
  const char *name,*line,*value;
} constants[]{
    {"MT_NULL","25","0"}, {"MT_MSG","26","1"}, {"MT_CHAR","27","2"},
    {"SM_RECORD","132","0"}, {"SM_INS","133","1"}, {"SM_PLAY","134","2"},
    {"SM_REPEAT_N","135","3"}, {"SM_STOP","136","4"},
};
constexpr auto count=std::size(functions)+std::size(constants)+2;

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  const bool buffer=name=="captured_macro_name";
  if (!buffer && name!="sys_macro_repeat_n")
    return false;
  Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] &&
            ReadGuestName(vm,var[3])==std::string(source)+(buffer?"3":"6") &&
            var[4] && ReadGuestName(vm,var[4])==index && !var[5] &&
            var[6] && ReadGuestName(vm,var[6])==name && var[8]==(buffer?144:8) &&
            var[9]==(GVF_ALIAS|GVF_IMPORT|(buffer?GVF_ARRAY:0)) && !var[11] &&
            var[15]==symbols.exports.at(name) && seen.insert(name).second,
        ("Invalid macro variable "+name).c_str());
  return true;
}

static void Define(const std::array<uint64_t,11> &def,const std::string &name,
                   const std::string &link,const std::string &help,
                   const std::string &value,std::set<std::string> &seen)
{
  for (const auto &entry:constants)
    if (name==entry.name) {
      Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
                link==std::string(source)+entry.line && help==index && value==entry.value &&
                seen.insert(name).second,("Invalid macro constant "+name).c_str());
      return;
    }
  Check(false,("Unexpected macro constant "+name).c_str());
}
}
