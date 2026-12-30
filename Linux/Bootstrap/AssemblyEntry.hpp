#pragma once

#include <algorithm>
#include <iterator>
#include <string_view>

// These macros put the first argument at the entry address. The editor
// and the address map must agree on the call site even for nested macros.
struct CAssemblyEntry
{
  std::string_view name;
  bool global;
  std::string_view guest{};
  bool imported=false;
  std::string_view cpp{};
};

static inline CAssemblyEntry AssemblyEntry(std::string_view row)
{
  row=row.substr(0,row.find(';'));
  const auto start=row.find_first_not_of(" \t");
  if (start==row.npos)
    return {};
  const auto space=row.find_first_of(" \t",start);
  if (space==row.npos)
    return {};
  const auto token=row.substr(start,space-start);
  const bool imported=token=="SPRITE_DRAW_IMPORT" || token=="COMPILER_IMPORT";
  const bool global=token=="HEAP_ALLOC_HOLYC" || token=="MESH_ENTRY" || imported;
  static constexpr std::string_view macros[]{
      "HOLYC_CPP","HOLYC_PRINT","HOLYC_COMMAND","IRQ_FRAME","GR_PRINT","DOC_TREE_PRINT",
      "EXE_PRINT","EXE_FILE","RUN_FILE",
      "GR_POINT","GR_DEPTH_GUEST","MATRIX_NEW","AMATH_INVERSE","HYPERBOLIC",
      "CALL_HOLYC_CALLBACK","CALL_HOLYC_CHECKED","F64_BINOP","F64_UNOP",
      "F64_ROUND","F64_EXP","F64_LOG","ODE_SCALE","ODE_KARP","MEMSET",
      "REP_IO","XCHG_HC","PUT_HEX","HEAP_QUERY","CLUS_REQUEST","BLK_TRANSFER","DRV_LOOKUP","DISK_RELEASE"};
  if (!global && std::find(std::begin(macros),std::end(macros),token)==std::end(macros))
    return {};
  const auto first=row.find_first_not_of(" \t",space);
  const auto comma=row.find(',',first);
  if (comma==row.npos || comma==first)
    return {};
  const auto name=row.substr(first,row.find_last_not_of(" \t",comma-1)-first+1);
  if ((name.front()>='0' && name.front()<='9') ||
      name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789")!=name.npos)
    return {};
  // These macros call their second argument. The block and drive
  // adapters have no third argument after the C++ entry.
  const bool disk=token=="BLK_TRANSFER" || token=="DRV_LOOKUP";
  const bool adapter=token=="HOLYC_CPP" || token=="HOLYC_COMMAND";
  if ((disk || adapter || token=="HEAP_ALLOC_HOLYC" ||
       token=="MESH_ENTRY") && name.ends_with("HC")) {
    const auto next=row.find_first_not_of(" \t",comma+1);
    const auto end=disk?row.size():row.find(',',next);
    if (end!=row.npos && end>next) {
      const auto callee=row.substr(next,row.find_last_not_of(" \t\r",end-1)-next+1);
      if (token=="MESH_ENTRY" && !callee.empty() && name.ends_with("GuestHC") &&
          name.substr(0,name.size()-7)==callee)
        return {name,global,callee};
      const auto stem=name.substr(0,name.size()-2);
      if (!stem.empty() && callee.starts_with(stem)) {
        const auto suffix=callee.substr(stem.size());
        if (adapter && suffix=="Cpp")
          return {name,global,{},false,callee};
        if (((token=="BLK_TRANSFER" || adapter) && suffix=="GuestCpp") ||
            (token=="DRV_LOOKUP" && suffix=="Cpp") ||
            (adapter && suffix=="AdapterCpp") || (token=="HOLYC_CPP" && suffix.empty()) ||
            (token=="HEAP_ALLOC_HOLYC" &&
             (suffix=="Cpp" || suffix=="OrThrowCpp" ||
              suffix=="FromHolyC" || suffix=="OrThrowFromHolyC")))
          return {name,global,callee};
      }
    }
  }
  return {name,global,{},imported};
}
