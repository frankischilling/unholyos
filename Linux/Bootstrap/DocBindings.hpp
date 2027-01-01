#pragma once

#include "NativeBodyName.hpp"
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

struct CDocBindings
{
  std::map<std::string,std::string> modules;
  std::set<std::string> commands;
};

// Use the same public names as MakeBIN. The import list alone omits
// kernel entries that the current compiler does not call.
static CDocBindings DocBindings()
{
  CDocBindings result;
  auto &names=result.modules;
  auto bind=[&](const std::string &name,const std::string &definition) {
    auto [it,added]=names.try_emplace(name,definition);
    if (definition.empty() || (!added && it->second!=definition))
      throw std::runtime_error("Conflicting native binding for "+name);
  };
  std::ifstream manifest("Compiler/Compiler.bindings");
  for (std::string row;std::getline(manifest,row);) {
    std::istringstream input(row);
    std::string command,label,name;
    if (!(input>>command))
      continue;
    if (command=="import") {
      if (!(input>>command) || command!="native")
        continue;
    } else if (command!="export")
      continue;
    if (!(input>>label>>name))
      throw std::runtime_error("Incomplete binding in "+row);
    if (name.starts_with("__unholyos_"))
      bind(name,NativeBodyName(label));
    else if (command=="export" && label==name+"HC")
      result.commands.insert(name);
  }
  if (!manifest.eof())
    throw std::runtime_error("Could not read Compiler/Compiler.bindings");

  // Prefer the linker's import name. A C++ declaration can use an
  // asm name, as RaiseHolyCEntry does in Kernel/KernelB.UHPP.
  static constexpr std::pair<std::string_view,std::string_view> exports[]{
#define KERNEL_EXPORT(label,value) {"__unholyos_sysv." label,#value},
#include "../../Kernel/KLoadNativeExports.inc"
#undef KERNEL_EXPORT
#define KERNEL_EXPORT(label,value) {label,#value},
#include "../../Kernel/KLoadExports.inc"
#undef KERNEL_EXPORT
  };
  constexpr std::string_view prefix="reinterpret_cast<uintptr_t>(";
  for (auto [label,value]:exports) {
    if (!label.starts_with("__unholyos_")) {
      if (value.starts_with(prefix) && value.ends_with("HC)") &&
          value.substr(prefix.size(),value.size()-prefix.size()-3)==label)
        result.commands.emplace(label);
      continue;
    }
    if (names.contains(std::string(label)))
      continue;
    if (!value.starts_with(prefix) || !value.ends_with(")"))
      throw std::runtime_error("Expected a kernel binding for "+std::string(label));
    value.remove_prefix(prefix.size());
    value.remove_suffix(1);
    if (value.starts_with('&'))
      value.remove_prefix(1);
    bind(std::string(label),std::string(value));
  }
  return result;
}
