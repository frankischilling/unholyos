#pragma once

struct CHomeSignature
{
  std::string_view name;
  uint32_t argc;
  uint64_t return_size;
  bool is_public;
  std::string_view source;

  std::string_view Label() const
  {
    if (name=="HiCall")
      return "_HI_CALL";
    if (name=="HiMemCpy")
      return "_HI_MEMCPY";
    return name;
  }

  bool MatchesLabel(std::string_view label,std::string_view link) const
  {
    if (Label()!=label)
      return false;
    if (name=="HiCall")
      return link=="FL:::/Adam/Opt/Boot/BootRAM.HC,3";
    if (name=="HiMemCpy")
      return link=="FL:::/Adam/Opt/Boot/BootRAM.HC,13";
    return link.starts_with("FL:::/") && link.substr(6)==source;
  }

  bool Matches(CMonitor &vm,const std::array<uint64_t,21> &fun) const
  {
    const bool boot=Label()!=name;
    const unsigned flags=(return_size?FF_RET1:0)|(boot?FF__EXTERN:0);
    return fun[3] && ReadGuestName(vm,fun[3])==std::string("FL:::/")+std::string(source) &&
           fun[4] && ReadGuestName(vm,fun[4])==(boot?"Call":"Cmd Line (Typically)") &&
           (fun[10]>>48)==flags && !fun[5] && bool(fun[11])==bool(argc) &&
           uint32_t(fun[17])==argc && fun[16] && bool(fun[2]&HTF_PUBLIC)==is_public;
  }
};

static constexpr CHomeSignature home_signatures[]{
    {"F",2,8,true,"Doc/Source/HomeWrappers.HC.Z,8"},
    {"R",3,8,true,"Doc/Source/HomeWrappers.HC.Z,13"},
    {"FD",2,8,true,"Doc/Source/HomeWrappers.HC.Z,18"},
    {"RD",3,8,true,"Doc/Source/HomeWrappers.HC.Z,23"},
    {"TimeIns",0,0,false,"Doc/Source/HomeKeyPlugIns.HC.Z,4"},
    {"MyPutKey",2,1,false,"Doc/Source/HomeKeyPlugIns.HC.Z,11"},
    {"MyPutS",1,1,false,"Doc/Source/HomeKeyPlugIns.HC.Z,197"},
    {"UserStartUp",0,0,false,"Doc/Source/HomeSys.HC.Z,4"},
    {"SrvStartUp",0,0,false,"Doc/Source/HomeSys.HC.Z,14"},
    {"StartUpTasks",0,0,false,"Doc/Source/HomeSys.HC.Z,22"},
    {"HiCall",1,8,false,"Adam/Opt/Boot/BootRAM.HC,29"},
    {"HiMemCpy",3,8,false,"Adam/Opt/Boot/BootRAM.HC,30"}};

static const CHomeSignature *HomeSignature(std::string_view name)
{
  const auto *signature=std::ranges::find(home_signatures,name,&CHomeSignature::name);
  return signature==std::end(home_signatures) ? nullptr : signature;
}
