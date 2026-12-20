#pragma once

#include "TestBootJobHeaders.hpp"

// Terry A. Davis's Adam/DolDoc/DocWidgetWiz.HC.
namespace WidgetHeaders {
constexpr char index[]="DolDoc/Misc";
constexpr char source[]="FL:::/Doc/Source/Adam/DolDoc/DocWidgetWiz.HC.Z,";
constexpr JobHeaders::CBinding functions[]{
    {"PopUpLinkType","DocWidgetWiz.HC.Z,7",index,FF_RET1,1,false},
    {"GetLink","DocWidgetWiz.HC.Z,163",index,FF_RET1,6,false},
    {"EdInsLink","DocWidgetWiz.HC.Z,352",index,0,0,false},
    {"PopUpColorType","DocWidgetWiz.HC.Z,392",index,0,0,false},
    {"PopUpPageSettingType","DocWidgetWiz.HC.Z,407",index,0,0,false},
    {"EdInsColor","DocWidgetWiz.HC.Z,423",index,0,0,false},
    {"EdInsPageSetting","DocWidgetWiz.HC.Z,447",index,0,0,false},
    {"PopUpWidgetType","DocWidgetWiz.HC.Z,481",index,0,0,false},
    {"EdInsText","DocWidgetWiz.HC.Z,528",index,0,0,false},
    {"EdInsSong","DocWidgetWiz.HC.Z,573",index,0,0,false},
    {"EdInsHtml","DocWidgetWiz.HC.Z,586",index,0,0,false},
    {"EdInsMacroMenu","DocWidgetWiz.HC.Z,614",index,FF_RET1,1,false},
    {"EdInsBttn","DocWidgetWiz.HC.Z,679",index,0,0,false},
    {"EdInsCursorMovement","DocWidgetWiz.HC.Z,739",index,0,0,false},
    {"EdInsData","DocWidgetWiz.HC.Z,789",index,0,0,false},
    {"EdInsCheckBox","DocWidgetWiz.HC.Z,842",index,0,0,false},
    {"EdInsLst","DocWidgetWiz.HC.Z,870",index,0,0,false},
    {"EdInsHexEd","DocWidgetWiz.HC.Z,906",index,0,0,false},
    {"EdInsBin","DocWidgetWiz.HC.Z,931",index,FF_RET1,2,false},
    {"EdInsTree","DocWidgetWiz.HC.Z,966",index,0,0,false},
    {"EdInsWidgetWiz","DocWidgetWiz.HC.Z,985",index,0,0,false},
    {"PopUpSpriteType","DocWidgetWiz.HC.Z,1050",index,0,0,false},
    {"EdSpriteLink","DocWidgetWiz.HC.Z,1094",index,FF_RET1,2,false},
    {"EdSprite","DocWidgetWiz.HC.Z,1107",index,FF_RET1,1,false},
};
constexpr struct {
  const char *name,*line,*value;
} constants[]{
    {"WIZ_HIGHLIGHT_ON","478","(DOCT_ERROR+1)"},
    {"WIZ_HIGHLIGHT_OFF","479","(DOCT_ERROR+2)"},
    {"EST_SPRITE","1042","0"},
    {"EST_SPRITE_PTR","1043","1"},
    {"EST_DUP_SPRITE","1044","2"},
    {"EST_SPRITE_SIZE","1045","3"},
    {"EST_SPRITE_MACRO","1046","4"},
    {"EST_SPRITE_MENU","1047","5"},
    {"EST_SPRITE_LINK","1048","6"},
};
constexpr auto count=std::size(functions)+std::size(constants)+1;

static bool Footer(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                   const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  if (name!="ctrl_L_footer")
    return false;
  Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] && ReadGuestName(vm,var[3])==
            std::string(source)+"3" && var[4] && ReadGuestName(vm,var[4])==index &&
            !var[5] && var[6] && ReadGuestName(vm,var[6])==name && var[8]==8 &&
            var[9]==(GVF_ALIAS|GVF_IMPORT) && !var[11] && var[15]==symbols.exports.at(name) &&
            ReadGuestName(vm,ReadPhysical<1>(vm,var[15])[0])==
                "\n$MU-X+Q,\"Abort\",LE=DOCM_CANCEL$\n"
                "\n\n$LK+PU,\"Click for Help\",A=\"FI:::/Doc/Widget.DD\"$\n" &&
            seen.insert(name).second,"Invalid widget footer");
  return true;
}

static void Define(const std::string &name,const std::string &link,const std::string &help,
                   const std::string &value,std::set<std::string> &seen)
{
  for (const auto &entry:constants)
    if (name==entry.name) {
      Check(value==entry.value && link==std::string(source)+entry.line &&
                help==index && seen.insert(name).second,("Invalid widget constant "+name).c_str());
      return;
    }
  Check(false,("Unexpected widget constant "+name).c_str());
}
}
