#pragma once

#include "TestBootJobHeaders.hpp"

// Terry A. Davis's Adam/Ctrls/CtrlsA.HC.
namespace ControlHeaders {
constexpr char source[]="FL:::/Doc/Source/Adam/Ctrls/CtrlsA.HC.Z,";
constexpr JobHeaders::CBinding functions[]{
    {"CtrlFindUnique","CtrlsA.HC.Z,1","Ctrls",FF_RET1,2,true},
    {"CtrlsUpdate","CtrlsA.HC.Z,13","Ctrls",FF_RET1,1,false},
    {"CtrlInsideRect","CtrlsA.HC.Z,37","Ctrls",FF_RET1,3,false},
    {"CtrlInside","CtrlsA.HC.Z,46","Ctrls",FF_RET1,3,true},
    {"DrawCtrls","CtrlsA.HC.Z,57","Ctrls",FF_RET1,1,false},
    {"DrawWinScroll","CtrlsA.HC.Z,108","Ctrls",FF_RET1,2,false},
    {"WinDerivedScrollValsUpdate","CtrlsA.HC.Z,125","Ctrls",FF_RET1,1,false},
    {"LeftClickHWinScroll","CtrlsA.HC.Z,158","Ctrls",FF_RET1,4,false},
    {"LeftClickVWinScroll","CtrlsA.HC.Z,174","Ctrls",FF_RET1,4,false},
    {"WheelChangeWinScroll","CtrlsA.HC.Z,190","Ctrls",FF_RET1,2,false},
    {"WinScrollsInit","CtrlsA.HC.Z,199","Ctrls",FF_RET1,1,false},
    {"DrawViewAnglesCtrl","CtrlsA.HC.Z,234","Ctrls",FF_RET1,2,false},
    {"UpdateDerivedViewAnglesCtrl","CtrlsA.HC.Z,318","Ctrls",FF_RET1,1,false},
    {"LeftClickViewAngles","CtrlsA.HC.Z,333","Ctrls",FF_RET1,4,false},
    {"ViewAnglesNew","CtrlsA.HC.Z,352","Ctrls",FF_RET1,1,true},
    {"ViewAnglesDel","CtrlsA.HC.Z,379","Ctrls",FF_RET1,1,true},
};
constexpr struct {
  const char *name,*line,*value;
} constants[]{
    {"WIN_SCROLL_SIZE","106","8"},
    {"WIN_SCROLL_BORDER_BONUS","107","4"},
    {"VIEWANGLES_SPACING","229","22"},
    {"VIEWANGLES_RANGE","230","48"},
    {"VIEWANGLES_BORDER","231","2"},
    {"VIEWANGLES_SNAP","232","2"},
};
constexpr auto count=std::size(functions)+std::size(constants);

static void Define(const std::string &name,const std::string &link,const std::string &help,
                   const std::string &value,std::set<std::string> &seen)
{
  for (const auto &entry:constants)
    if (name==entry.name) {
      Check(value==entry.value && link==std::string(source)+entry.line &&
                help=="Ctrls" && seen.insert(name).second,("Invalid control constant "+name).c_str());
      return;
    }
  Check(false,("Unexpected control constant "+name).c_str());
}
}
