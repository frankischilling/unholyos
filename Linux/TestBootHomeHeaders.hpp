#pragma once

struct CHomeSignature
{
  std::string_view name;
  uint32_t argc;
  uint64_t return_size;
  bool is_public;

  std::string_view Label() const
  {
    if (name=="HiCall")
      return "_HI_CALL";
    if (name=="HiMemCpy")
      return "_HI_MEMCPY";
    return name;
  }
};

static constexpr CHomeSignature home_signatures[]{
    {"F",2,8,true},{"R",3,8,true},{"FD",2,8,true},{"RD",3,8,true},
    {"TimeIns",0,0,false},{"MyPutKey",2,1,false},{"MyPutS",1,1,false},
    {"UserStartUp",0,0,false},{"SrvStartUp",0,0,false},
    {"StartUpTasks",0,0,false},
    {"HiCall",1,8,false},{"HiMemCpy",3,8,false}};

static const CHomeSignature *HomeSignature(std::string_view name)
{
  const auto *signature=std::ranges::find(home_signatures,name,&CHomeSignature::name);
  return signature==std::end(home_signatures) ? nullptr : signature;
}
