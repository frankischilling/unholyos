#pragma once

#include "TestBootJobHeaders.hpp"

// Terry A. Davis's menu, button, AutoComplete and window definitions.
namespace ControlHeaders {
constexpr JobHeaders::CBinding adam[]{
    {"HostChgDsk","Host.HC.Z,3","Misc/Host",FF_RET1,1,true},
    {"MenuTask","Menu.HC.Z,4","Menus",0,0,false},
    {"MenuSubEntryFind","Menu.HC.Z,15","Menus",FF_RET1,2,true},
    {"MenuEntryFind","Menu.HC.Z,25","Menus",FF_RET1,2,true},
    {"MenuNewSub","Menu.HC.Z,44","Menus",FF_RET1,2,false},
    {"MenuNew","Menu.HC.Z,85","Menus",FF_RET1,3,true},
    {"MenuFile","Menu.HC.Z,103","Menus",FF_RET1,3,true},
    {"MenuDelSub","Menu.HC.Z,112","Menus",FF_RET1,1,false},
    {"MenuDel","Menu.HC.Z,126","Menus",FF_RET1,1,true},
    {"MenuEntryWidth","Menu.HC.Z,139","Menus",FF_RET1,1,false},
    {"MenuPush","Menu.HC.Z,150","Menus",FF_RET1,1,true},
    {"MenuFilePush","Menu.HC.Z,158","Menus",FF_RET1,1,true},
    {"MenuPop","Menu.HC.Z,166","Menus",0,0,true},
    {"DrawMenu","Menu.HC.Z,174","Menus",FF_RET1,1,false},
    {"ACDWordsLoad","AutoComplete/ACInit.HC.Z,5","AutoComplete/Dictionary",0,0,true},
    {"ACHashAdd","AutoComplete/ACInit.HC.Z,44","AutoComplete",FF_RET1,1,false},
    {"ACSingleFileAdd","AutoComplete/ACInit.HC.Z,61","AutoComplete",FF_RET1,1,false},
    {"ACMainFileLstTraverse","AutoComplete/ACInit.HC.Z,93","AutoComplete",FF_RET1,1,false},
    {"ACProgressTask","AutoComplete/ACInit.HC.Z,112","AutoComplete",FF_RET1,1,false},
    {"ACInit","AutoComplete/ACInit.HC.Z,127","AutoComplete",FF_RET1,1,true},
    {"AutoCompleteSize","AutoComplete/ACInit.HC.Z,163","AutoComplete",0,0,false},
    {"ACDDictWordsAdd","AutoComplete/ACTask.HC.Z,2","AutoComplete/Dictionary",FF_RET1,1,false},
    {"ACDocRst","AutoComplete/ACTask.HC.Z,20","AutoComplete",FF_RET1,2,false},
    {"ACSkipCrap","AutoComplete/ACTask.HC.Z,34","AutoComplete",FF_RET1,2,false},
    {"ACPriorWordInStr","AutoComplete/ACTask.HC.Z,47","AutoComplete",FF_RET1,4,false},
    {"ACFillInAdd","AutoComplete/ACTask.HC.Z,63","AutoComplete",FF_RET1,1,false},
    {"ACPutChoices","AutoComplete/ACTask.HC.Z,83","AutoComplete",FF_RET1,4,false},
    {"ACTaskNormal","AutoComplete/ACTask.HC.Z,143","AutoComplete",FF_RET1,4,false},
    {"ACTaskCtrl","AutoComplete/ACTask.HC.Z,167","AutoComplete",FF_RET1,4,false},
    {"ACTaskAlt","AutoComplete/ACTask.HC.Z,196","AutoComplete",FF_RET1,4,false},
    {"ACTaskEndCB","AutoComplete/ACTask.HC.Z,209","AutoComplete",0,0,false},
    {"ACTask","AutoComplete/ACTask.HC.Z,215","AutoComplete",FF_RET1,1,false},
    {"AutoComplete","AutoComplete/ACTask.HC.Z,259","AutoComplete",FF_RET1,1,true},
    {"ACDDefGet","AutoComplete/ACFill.HC.Z,2","AutoComplete/Dictionary",FF_RET1,2,true},
    {"ACDDefsGet","AutoComplete/ACFill.HC.Z,46","AutoComplete/Dictionary",FF_RET1,1,true},
    {"ACDWordPtAt","AutoComplete/ACFill.HC.Z,91","AutoComplete/Dictionary",FF_RET1,1,true},
    {"ACDFillin","AutoComplete/ACFill.HC.Z,138","AutoComplete/Dictionary",FF_RET1,1,false},
    {"ACDDefsPut","AutoComplete/ACFill.HC.Z,150","AutoComplete/Dictionary",FF_RET1,3,true},
    {"ACDPopUpDef","AutoComplete/ACFill.HC.Z,193","AutoComplete/Dictionary",FF_RET1,3,false},
    {"ACDDef","AutoComplete/ACFill.HC.Z,201","AutoComplete/Dictionary",FF_RET1,2,false},
    {"ACFillIn","AutoComplete/ACFill.HC.Z,208","AutoComplete",FF_RET1,1,false},
    {"ACMan","AutoComplete/ACFill.HC.Z,218","AutoComplete",FF_RET1,2,false},
    {"DrawCtrlBttn","Ctrls/CtrlsBttn.HC.Z,12","Ctrls",FF_RET1,2,false},
    {"LeftClickCtrlBttn","Ctrls/CtrlsBttn.HC.Z,32","Ctrls",FF_RET1,4,false},
    {"CtrlBttnNew","Ctrls/CtrlsBttn.HC.Z,42","Ctrls",FF_RET1,8,true},
    {"CtrlBttnDel","Ctrls/CtrlsBttn.HC.Z,85","Ctrls",FF_RET1,1,true},
    {"CtrlSliderGet","Ctrls/CtrlsSlider.HC.Z,15","Ctrls",0,0,false},
    {"TemplateCtrlSlider","Ctrls/CtrlsSlider.HC.Z,44","Ctrls",FF_RET1,1,false},
    {"DrawProgressBars","Win.HC.Z,29","Windows",FF_RET1,1,false},
    {"DrawWinGrid","Win.HC.Z,89","Windows",FF_RET1,1,false},
    {"WinGrid","Win.HC.Z,100","Windows",FF_RET1,1,false},
    {"CtrlAltG","Win.HC.Z,113","Windows",FF_RET1,1,false},
    {"ExtendedASCII","Win.HC.Z,124","Windows",0,0,false},
    {"CtrlAltA","Win.HC.Z,150","Windows",FF_RET1,1,false},
    {"WinScrollNull","Win.HC.Z,157","Windows",FF_RET1,2,true},
    {"WinScrollRestore","Win.HC.Z,167","Windows",FF_RET1,2,true},
    {"DrawMs","Win.HC.Z,174","Windows",FF_RET1,1,false},
    {"WinFinalUpdate","Win.HC.Z,202","Windows",FF_RET1,1,false},
    {"WinMsUpdate","Win.HC.Z,219","Windows",0,0,false},
    {"WinRefocus","Win.HC.Z,256","Windows",FF_RET1,1,true},
    {"WinOnTopWindows","Win.HC.Z,274","Windows",0,0,false},
    {"WinToTop","Win.HC.Z,301","Windows",FF_RET1,2,true},
    {"WinFocus","Win.HC.Z,344","Windows",FF_RET1,1,true},
    {"WinHorz","Win.HC.Z,357","Windows",FF_RET1,3,true},
    {"WinVert","Win.HC.Z,391","Windows",FF_RET1,3,true},
    {"WinTileHorz","Win.HC.Z,425","Windows",0,0,true},
    {"WinTileVert","Win.HC.Z,465","Windows",0,0,true},
    {"WinMax","Win.HC.Z,503","Windows",FF_RET1,1,true},
    {"WinBorder","Win.HC.Z,517","Windows",FF_RET1,2,true},
    {"Refresh","WinMgr.HC.Z,3","Windows;Task/Delay",FF_RET1,2,true},
    {"WinQueIPMsgs","WinMgr.HC.Z,36","Windows",FF_RET1,1,false},
    {"WinCalcIdles","WinMgr.HC.Z,189","Windows",0,0,false},
    {"WinMgrSleep","WinMgr.HC.Z,220","Windows",FF_RET1,1,false},
    {"WinCursorPosSet","WinMgr.HC.Z,315","Windows",FF_RET1,4,false},
    {"WinKeyNavMenu","WinMgr.HC.Z,347","Windows",0,0,false},
    {"WinMgrTask","WinMgr.HC.Z,418","Windows",FF_RET1,1,false},
    {"DrawGrabMs","AMouse.HC.Z,11","Graphics/Misc;Mouse/Ptr",FF_RET1,4,true},
};

static void WinManager(CMonitor &vm,const CBootSymbols &symbols,
                       const std::array<uint64_t,17> &var,uint64_t &decl,uint64_t &def)
{
  Check(var[3] && var[4] && !var[5] && !var[6] && var[8]==sizeof(CWinMgrGlbls) &&
            var[15]==symbols.exports.at("winmgr"),"Invalid winmgr storage");
  if (!def) {
    Check(uint32_t(var[2])==(HTT_GLBL_VAR|HTF_PUBLIC) && var[9]==GVF_ALIAS &&
              ReadGuestName(vm,var[3])=="FL:::/Doc/Source/Adam/Win.HC.Z,9" &&
              ReadGuestName(vm,var[4])=="Windows","Invalid public winmgr definition");
    def=var[15];
  } else {
    Check(!decl && uint32_t(var[2])==(HTT_GLBL_VAR|HTF_UNRESOLVED) &&
              var[9]==(GVF_ALIAS|GVF_EXTERN) && ReadGuestName(vm,var[4])=="Hash/System" &&
              ReadGuestName(vm,var[3]).ends_with("/Adam/AExts.HC,95"),
          "Invalid winmgr forward declaration");
    decl=var[15];
  }
}

static bool MenuAlias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                      const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  if (name!="sys_cur_submenu_entry")
    return false;
  Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] &&
            ReadGuestName(vm,var[3])=="FL:::/Doc/Source/Adam/Menu.HC.Z,12" &&
            var[4] && ReadGuestName(vm,var[4])=="Menus" && !var[5] &&
            var[6] && ReadGuestName(vm,var[6])==name && var[8]==sizeof(CMenuEntry *) &&
            var[9]==(GVF_ALIAS|GVF_IMPORT) && !var[11] &&
            var[15]==symbols.exports.at(name) && seen.insert(name).second,
        "Invalid selected menu entry");
  return true;
}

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
constexpr char win[]="FL:::/Doc/Source/Adam/Win.HC.Z,";
constexpr char buttons[]="FL:::/Doc/Source/Adam/Ctrls/CtrlsBttn.HC.Z,";
constexpr struct {
  const char *name,*line,*value,*path=source,*topic="Ctrls";
} constants[]{
    {"WIN_SCROLL_SIZE","106","8"},
    {"WIN_SCROLL_BORDER_BONUS","107","4"},
    {"VIEWANGLES_SPACING","229","22"},
    {"VIEWANGLES_RANGE","230","48"},
    {"VIEWANGLES_BORDER","231","2"},
    {"VIEWANGLES_SNAP","232","2"},
    {"BTTN_BORDER","1","2",buttons},
    {"BTF_DONT_FREE","3","1",buttons},
    {"PROGRESS_BAR_HEIGHT","27","20",win,"Windows"},
    {"PROGRESS_BAR_WIDTH","28","(3*GR_WIDTH/4)",win,"Windows"},
};
constexpr auto count=std::size(functions)+std::size(constants)+std::size(adam)+2;

static bool IsControlDefine(const std::string &link)
{
  return link.starts_with(source) || link.starts_with(buttons) || link.starts_with(win);
}

static void Define(const std::string &name,const std::string &link,const std::string &help,
                   const std::string &value,std::set<std::string> &seen)
{
  for (const auto &entry:constants)
    if (name==entry.name) {
      Check(value==entry.value && link==std::string(entry.path)+entry.line &&
                help==entry.topic && seen.insert(name).second,("Invalid control constant "+name).c_str());
      return;
    }
  Check(false,("Unexpected control constant "+name).c_str());
}
}
