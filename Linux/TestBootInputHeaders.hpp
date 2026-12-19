#pragma once

// Signatures from Terry A. Davis's Kernel/KernelC.HH and the original DVD.
namespace InputHeaders {
constexpr JobHeaders::CBinding functions[]{
    {"PutKey","KeyDev.HC.Z,1","Char/Output;StdOut",FF_RET1,2,true},
    {"PutChars","KeyDev.HC.Z,20","Char/Output;StdOut",FF_RET1,1,true},
    {"PutS","KeyDev.HC.Z,29","Char/Output;StdOut",FF_RET1,1,false},
    {"KeyDescSet","KeyDev.HC.Z,56","Keyboard Devices/System;Char/System",FF_DOT_DOT_DOT,1,true},
    {"KeyDevRem","KeyDev.HC.Z,64","Keyboard Devices/System;Char/System",FF_RET1,1,true},
    {"KeyDevAdd","KeyDev.HC.Z,70","Keyboard Devices/System;Char/System",FF_RET1,4,true},
    {"CtrlAltCBSet","KeyDev.HC.Z,178","Keyboard Devices/System;Char/System",FF_RET1,5,true},
    {"KbdTypeMatic","SerialDev/Keyboard.HC.Z,86",JobHeaders::MsgInput,FF_RET1,1,true},
    {"Char2ScanCode","SerialDev/Keyboard.HC.Z,100","Char/Conversion",FF_RET1,2,true},
    {"ScanCode2Char","SerialDev/Keyboard.HC.Z,136","Char/Conversion",FF_RET1,1,true},
    {"Char2KeyName","SerialDev/Keyboard.HC.Z,201","Char/Conversion",FF_RET1,2,true},
    {"ScanCode2KeyName","SerialDev/Keyboard.HC.Z,248","Char/Conversion",FF_RET1,1,true},
    {"KbdInit","SerialDev/Keyboard.HC.Z,424",JobHeaders::MsgInput,0,0,false},
    {"KbdMsgsQue","SerialDev/Keyboard.HC.Z,467",JobHeaders::MsgInput,0,0,false},
    {"KbdMsEvtTime","SerialDev/Keyboard.HC.Z,486",JobHeaders::MsgInput,0,0,true},
    {"GridInit","SerialDev/Mouse.HC.Z,1","Mouse",0,0,true},
    {"MsUpdate","SerialDev/Mouse.HC.Z,9","Mouse/Ptr",FF_RET1,5,false},
    {"MsSet","SerialDev/Mouse.HC.Z,42","Mouse",FF_RET1,5,true},
    {"MsInit","SerialDev/Mouse.HC.Z,63","Mouse/Ptr",0,0,false},
    {"MsHardDrvrInstall","SerialDev/Mouse.HC.Z,294",JobHeaders::MsgInput,0,0,false},
    {"KbdMsHndlr","SerialDev/Mouse.HC.Z,313",JobHeaders::MsgInput,FF_RET1,2,false},
    {"KbdMsInit","SerialDev/Mouse.HC.Z,348",JobHeaders::MsgInput,0,0,false},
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

constexpr struct {
  const char *name;
  unsigned line,size;
  const char *index;
  bool published;
} records[]{
    {"CKbdStateGlbls",2958,130,"Keyboard Devices;Char/Input;StdIn",true},
    {"CMsHardStateGlbls",2979,131,"Mouse",true},
    {"CMsStateGlbls",2998,168,"Mouse",true},
    {"CGridGlbls",3020,80,"Mouse",true},
    {"CKeyDevEntry",3754,48,"Keyboard Devices/System",false},
    {"CKeyDevGlbls",3762,240,"Keyboard Devices/System",false},
};

static void Record(CMonitor &vm,const std::string &name,const std::array<uint64_t,16> &cls,
                   std::set<std::string> &seen)
{
  for (const auto &entry:records)
    if (name==entry.name) {
      Check(uint32_t(cls[2])==(HTT_CLASS|(entry.published ? HTF_PUBLIC : 0)) &&
                cls[8]==entry.size && ReadGuestName(vm,cls[3])==
                    "FL:::/Kernel/KernelA.HH,"+std::to_string(entry.line) &&
                cls[4] && ReadGuestName(vm,cls[4])==entry.index && seen.insert(name).second,
            ("Invalid input record "+name).c_str());
      return;
    }
}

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
