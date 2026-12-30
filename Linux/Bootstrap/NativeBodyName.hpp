#pragma once

#include "../../Kernel/KernelA.UHPP"
#include <algorithm>
#include <cstdlib>
#include <cxxabi.h>
#include <memory>
#include <string>
#include <string_view>

// Keep the enclosing C++ name when GCC splits a function or the linker
// retains a local template instantiation.
static std::string NativeBodyName(const std::string &symbol)
{
  auto name=symbol.substr(0,symbol.find('.'));
  if (name.starts_with("_Z")) {
    int status;
    std::unique_ptr<char,decltype(&std::free)> text(
        abi::__cxa_demangle(name.c_str(),nullptr,nullptr,&status),&std::free);
    if (!status && text) {
      name=text.get();
      constexpr std::string_view local="(anonymous namespace)::";
      if (name.starts_with(local))
        name.erase(0,local.size());
      // Clang spells a lambda in an extern "C" function as
      // Name::$_0::operator() or Name::$_0::__invoke. Keep the owner
      // and the lambda's line table, as for a local in a C++ function.
      if (const auto lambda=name.find("::$_");lambda!=name.npos)
        name.resize(lambda);
      // A template can include a complete function signature in one of
      // its arguments. Keep the qualified name of the outer function.
      name.resize(std::min(name.size(),name.find_first_of("<(")));
      if (const auto space=name.rfind(' ');space!=name.npos)
        name.erase(0,space+1);
    }
  }
  if (name.empty() || name.size()>=STR_LEN || name.find_first_of("$\"\\\r\n")!=name.npos)
    return {};
  return name;
}
