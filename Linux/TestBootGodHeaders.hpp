#pragma once

namespace GodHeaders {
constexpr char root[]="FL:::/Doc/Source/Adam/God/";
constexpr char song[]="FL:::/Doc/Source/Adam/God/GodSong.HC.Z,";
constexpr char sprite[]="God;Graphics/Sprite;Sprites";
constexpr JobHeaders::CBinding functions[]{
    {"TimeStampCB","HolySpirit.HC.Z,2","God",FF_RET1,3,false},
    {"KbdMsTimeCB","HolySpirit.HC.Z,9","God",FF_RET1,3,false},
    {"PopUpTimerOk","HolySpirit.HC.Z,16","God",FF_RET1,2,false},
    {"GodPick","HolySpirit.HC.Z,33","God",FF_RET1,1,false},
    {"GodBitsIns","HolySpirit.HC.Z,42","God",FF_RET1,2,true},
    {"GodHexIns","HolySpirit.HC.Z,51","God",FF_RET1,1,true},
    {"GodBits","HolySpirit.HC.Z,62","God",FF_RET1,2,true},
    {"GodInit","HolySpirit.HC.Z,76","God",FF_RET1,2,true},
    {"GodWordStr","HolySpirit.HC.Z,138","God",FF_RET1,1,true},
    {"GodWord","HolySpirit.HC.Z,146","God",FF_RET1,1,true},
    {"GodBiblePassage","HolySpirit.HC.Z,152","God",FF_RET1,1,true},
    {"BibleInit","GodBible.HC.Z,2","God",0,0,false},
    {"BibleLine2Verse","GodBible.HC.Z,144","God",FF_RET1,2,true},
    {"BookLines","GodBible.HC.Z,217","God",FF_RET1,4,true},
    {"BibleVerse","GodBible.HC.Z,240","God",FF_RET1,3,true},
    {"BibleDoc","GodBible.HC.Z,280","God",0,0,true},
    {"BibleView","GodBible.HC.Z,336","God",0,0,true},
    {"CtrlAltB","GodBible.HC.Z,344","God",FF_RET1,1,false},
    {"InsNote","GodSong.HC.Z,14","God",FF_RET1,4,false},
    {"GodSongStr","GodSong.HC.Z,57","God",0,0,true},
    {"GodSong","GodSong.HC.Z,164","God",0,0,true},
    {"GodDoodleDraw","GodDoodle.HC.Z,3",sprite,FF_RET1,2,false},
    {"GodDoodleSmooth","GodDoodle.HC.Z,24",sprite,FF_RET1,1,false},
    {"GodDoodleBitsIns","GodDoodle.HC.Z,52",sprite,FF_RET1,2,false},
    {"GodDoodleHexIns","GodDoodle.HC.Z,61",sprite,FF_RET1,1,false},
    {"GodDoodleBits","GodDoodle.HC.Z,72",sprite,FF_RET1,1,false},
    {"GodDoodleSprite","GodDoodle.HC.Z,96",sprite,FF_RET1,1,true},
    {"GodDoodle","GodDoodle.HC.Z,185","God",FF_RET1,1,true},
};
constexpr const char *durations[]{
    "DUR_4","DUR_8_8","DUR_3_3_3","DUR_16_16_16_16","DUR_8DOT_16","DUR_8_16_16","DUR_16_16_8"};
constexpr const char *tables[]{"god_simple_songs","god_normal_songs","god_complex_songs"};
constexpr size_t binding_count=std::size(functions)+std::size(durations)+std::size(tables)+2;

static void Bits(const std::array<uint64_t,11> &def,const std::string &name,
                 const std::string &link,const std::string &help,const std::string &value,
                 std::set<std::string> &seen)
{
  const bool good=name=="GOD_GOOD_BITS";
  Check(link==std::string("FL:::/Doc/Source/Adam/God/GodExt.HC.Z,")+(good?"4":"3") &&
            help=="God" && value==(good?"24":"4") && uint32_t(def[2])==HTT_DEFINE_STR &&
            !def[9] && def[10]==UINT64_MAX && seen.insert(name).second,
        ("Invalid bit count "+name).c_str());
}

static void Duration(const std::array<uint64_t,11> &def,const std::string &name,
                     const std::string &link,const std::string &help,const std::string &value,
                     std::set<std::string> &seen)
{
  auto i=std::ranges::find(durations,name)-std::begin(durations);
  Check(size_t(i)<std::size(durations) && link==song+std::to_string(44+i) && help=="God" &&
            value==std::to_string(i) && uint32_t(def[2])==HTT_DEFINE_STR && !def[9] &&
            def[10]==UINT64_MAX && seen.insert(name).second,("Invalid song duration "+name).c_str());
}

static bool SongTable(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                      const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  auto i=std::ranges::find(tables,name)-std::begin(tables);
  if (size_t(i)==std::size(tables))
    return false;
  const uint64_t count=i==2 ? 9 : 5;
  Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] && var[4] &&
            ReadGuestName(vm,var[3])==song+std::to_string(52+i) &&
            ReadGuestName(vm,var[4])=="God" && !var[5] && !var[6] && var[8]==count &&
            var[9]==(GVF_ALIAS|GVF_ARRAY) && var[12] && ReadPhysical<3>(vm,var[12])[1]==count &&
            var[15]==symbols.exports.at(name) && seen.insert(name).second,
        ("Invalid rhythm table "+name).c_str());
  return true;
}
}
