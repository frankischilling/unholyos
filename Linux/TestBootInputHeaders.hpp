#pragma once

// Signatures from Terry A. Davis's Kernel/KernelC.HH and the original DVD.
namespace InputHeaders {
constexpr JobHeaders::CBinding functions[]{
    {"KbdTypeMatic","Keyboard.HC.Z,86",JobHeaders::MsgInput,FF_RET1,1,true},
    {"Char2ScanCode","Keyboard.HC.Z,100","Char/Conversion",FF_RET1,2,true},
    {"ScanCode2Char","Keyboard.HC.Z,136","Char/Conversion",FF_RET1,1,true},
    {"Char2KeyName","Keyboard.HC.Z,201","Char/Conversion",FF_RET1,2,true},
    {"ScanCode2KeyName","Keyboard.HC.Z,248","Char/Conversion",FF_RET1,1,true},
    {"KbdInit","Keyboard.HC.Z,424",JobHeaders::MsgInput,0,0,false},
    {"KbdMsgsQue","Keyboard.HC.Z,467",JobHeaders::MsgInput,0,0,false},
    {"KbdMsEvtTime","Keyboard.HC.Z,486",JobHeaders::MsgInput,0,0,true},
    {"GridInit","Mouse.HC.Z,1","Mouse",0,0,true},
    {"MsUpdate","Mouse.HC.Z,9","Mouse/Ptr",FF_RET1,5,false},
    {"MsSet","Mouse.HC.Z,42","Mouse",FF_RET1,5,true},
    {"MsInit","Mouse.HC.Z,63","Mouse/Ptr",0,0,false},
    {"MsHardDrvrInstall","Mouse.HC.Z,294",JobHeaders::MsgInput,0,0,false},
    {"KbdMsHndlr","Mouse.HC.Z,313",JobHeaders::MsgInput,FF_RET1,2,false},
    {"KbdMsInit","Mouse.HC.Z,348",JobHeaders::MsgInput,0,0,false},
};

constexpr struct {
  const char *name;
  unsigned line;
  const char *index;
  bool published;
} aliases[]{
    {"ms_grid",24,"Mouse",true},
    {"ms",25,"Mouse",true},
    {"ms_last",25,"Mouse",false},
    {"kbd",26,JobHeaders::MsgInput,true},
    {"keydev",27,"Keyboard Devices/System;Char/System",false},
    {"ms_hard",28,"Mouse",true},
    {"ms_hard_last",28,"Mouse",false},
};

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:aliases)
    if (name==entry.name) {
      Check(uint32_t(var[2])==(HTT_GLBL_VAR|(entry.published ? HTF_PUBLIC : 0)) &&
                var[3] && ReadGuestName(vm,var[3])==
                    "FL:::/Doc/Source/Kernel/KGlbls.HC.Z,"+std::to_string(entry.line) &&
                var[4] && ReadGuestName(vm,var[4])==entry.index && !var[5] && !var[6] &&
                var[9]==GVF_ALIAS && var[15]==symbols.exports.at(name) && seen.insert(name).second,
            ("Invalid input storage alias "+name).c_str());
      return true;
    }
  return false;
}
}
