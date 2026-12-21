#pragma once

// Signatures from Terry A. Davis's Kernel/KernelC.HH and the original DVD.
namespace InputHeaders {
constexpr char adam_root[]="FL:::/Doc/Source/Adam/";
constexpr JobHeaders::CBinding desktop[]{
    {"InGetStr","InFile.HC.Z,4","InFile;Help System/Training",FF_RET1,1,true},
    {"InPrint","InFile.HC.Z,26","InFile;Help System/Training",FF_DOT_DOT_DOT,2,true},
    {"InGetKey","InFile.HC.Z,37","InFile;Help System/Training",FF_RET1,2,true},
    {"InGetChar","InFile.HC.Z,58","InFile;Help System/Training",FF_DOT_DOT_DOT,0,true},
    {"InUntilKey","InFile.HC.Z,87","InFile;Help System/Training",FF_RET1,2,true},
    {"InUntilChar","InFile.HC.Z,96","InFile;Help System/Training",FF_DOT_DOT_DOT,0,true},
    {"InView","InFile.HC.Z,108","InFile;Help System/Training",0,0,true},
    {"InSetMsPlot","InFile.HC.Z,118","InFile;Help System/Training;Mouse",FF_RET1,4,false},
    {"InSetMs","InFile.HC.Z,125","InFile;Help System/Training;Mouse",FF_RET1,6,true},
    {"SettingsPush","TaskSettings.HC.Z,3","Task/Settings",FF_RET1,2,true},
    {"SettingsPop2","TaskSettings.HC.Z,62","Task/Settings",FF_RET1,2,false},
    {"SettingsPop","TaskSettings.HC.Z,89","Task/Settings",FF_RET1,2,true},
    {"WallPaper","WallPaper.HC.Z,17","Windows",FF_RET1,1,false},
    {"DrawTermBttn","WallPaper.HC.Z,125","Windows",FF_RET1,2,false},
    {"LeftClickTermBttn","WallPaper.HC.Z,131","Windows",FF_RET1,4,false},
    {"TermBttnNew","WallPaper.HC.Z,137","Windows",0,0,false},
    {"WallPaperInit","WallPaper.HC.Z,161","Windows",0,0,false},
};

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

constexpr size_t binding_count=std::size(functions)+std::size(desktop)+
                               std::size(records)+std::size(aliases)+3;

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
  if (name=="in_plot_l" || name=="in_plot_r" || name=="wall") {
    const auto link=name=="wall" ? "WallPaper.HC.Z,8" : "InFile.HC.Z,116";
    const auto index=name=="wall" ? "Windows" : "InFile;Help System/Training;Mouse";
    Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] && var[4] &&
              ReadGuestName(vm,var[3])==adam_root+std::string(link) &&
              ReadGuestName(vm,var[4])==index && !var[5] && !var[6] && var[8]==8 &&
              var[9]==GVF_ALIAS && var[15]==symbols.exports.at(name) && seen.insert(name).second,
          ("Invalid desktop storage alias "+name).c_str());
    return true;
  }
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
