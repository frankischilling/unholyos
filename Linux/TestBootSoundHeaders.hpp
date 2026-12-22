#pragma once

#include "TestBootJobHeaders.hpp"

// Terry A. Davis's separate Adam/Snd library supplements the DVD's ASnd.HC.
namespace SoundHeaders {
constexpr char root[]="FL:::/Doc/Source/Adam/Snd/";
constexpr char math[]="Snd/Math",files[]="Snd/Snd Files";
constexpr JobHeaders::CBinding functions[]{
    {"SinPhaseCont","SndMath.HC.Z,103",math,FF_RET1,4,false},
    {"SndWaveCtrlNew","SndMath.HC.Z,117",math,FF_RET1,4,true},
    {"SndWaveCtrlDel","SndMath.HC.Z,130",math,FF_RET1,1,true},
    {"SndWaveAddBuf","SndMath.HC.Z,143",math,FF_RET1,8,true},
    {"SndFileCreate","SndFile.HC.Z,19",files,FF_RET1,7,true}};

inline void Record(CMonitor &vm,const std::string &name,const auto &cls,
                   std::set<std::string> &found)
{
  const bool wave=name=="CSndWaveCtrl";
  if (wave || name=="CFileSND")
    Check(uint32_t(cls[2])==HTT_CLASS && cls[8]==(wave ? 72 : 26) &&
              ReadGuestName(vm,cls[3])==std::string(root)+(wave ? "MakeSnd.HC.Z,4" : "SndFile.HC.Z,4") &&
              ReadGuestName(vm,cls[4])==(wave ? "Snd" : files) && found.insert(name).second,
          ("Invalid sound class "+name).c_str());
}

inline void Define(const auto &def,const std::string &name,const std::string &link,
                   const std::string &help,const std::string &value,std::set<std::string> &found)
{
  static constexpr struct {
    const char *name,*source,*index,*value;
  } constants[]{
      {"WF_NULL","SndMath.HC.Z,135",math,"0"},
      {"WF_SQUARE","SndMath.HC.Z,136",math,"1"},
      {"WF_SINE","SndMath.HC.Z,137",math,"2"},
      {"WF_TRI","SndMath.HC.Z,138",math,"3"},
      {"WF_SAWTOOTH","SndMath.HC.Z,139",math,"4"},
      {"WF_NOISE","SndMath.HC.Z,140",math,"5"},
      {"WF_WAVEFORMS_NUM","SndMath.HC.Z,141",math,"6"},
      {"SNDFILE_SAMPLE_RATE","SndFile.HC.Z,2",files,"8000"},
      {"SND_FILE_DATA_MAX","SndFile.HC.Z,17",files,"0x7FFFFF00"}};
  for (const auto &c:constants)
    if (name==c.name && link==std::string(root)+c.source && help==c.index && value==c.value &&
        uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX && found.insert(name).second)
      return;
  Check(false,("Invalid sound constant "+name).c_str());
}
}
