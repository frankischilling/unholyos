#pragma once

#include "../../Adam/DolDoc/DocLinkIndex.UHPP"
#include "RedSeaMedia.hpp"
#include <filesystem>
#include <iostream>
#include <sstream>

static void VerifySymbolLines()
{
  using RedSeaMedia::Require;
  auto length=[](std::string_view text) {
    return DocSymbolLength(text.data(),text.data()+text.size());
  };
  constexpr std::string_view last="A,B.HC,9223372036854775807";
  Require(length(last)==last.size() && length("A.HC,01\r\nNext")==7 &&
          length("A.HC,1\nB.HC,2")==6,"Incorrect end of a manual destination");
  Require(!length("") && !length("A.HC,9223372036854775808") &&
          !length("A.HC,1\rNext") && !length(std::string_view("A.HC,1\0,2",9)),
          "Accepted a damaged manual destination");
}

// Trace includes on the finished DVD. The build machine can resolve an
// omitted file even when the guest editor cannot open it.
static void VerifyNativeLinks(const RedSeaMedia::CFiles &dvd,std::string_view symbols)
{
  using RedSeaMedia::Require;
  VerifySymbolLines();
  std::map<std::string,std::string> macros;
  size_t includes=0,links=0;
  for (const auto &[path,data]:dvd) {
    if (!path.ends_with(".asm") && !path.ends_with(".inc") &&
        !path.ends_with(".UHPP") && !path.ends_with(".UCPP"))
      continue;
    std::istringstream source(std::string(data.begin(),data.end()));
    std::string row;
    for (unsigned line=1;std::getline(source,row);line++) {
      const auto pos=row.find_first_not_of(" \t");
      if (pos==row.npos || (row[pos]!='%' && row[pos]!='#'))
        continue;
      std::istringstream fields(row);
      std::string directive,name;
      if (!(fields>>directive>>name))
        continue;
      if (directive=="#include" || directive=="%include") {
        if (name.size()<3 || name.front()!='"' || name.back()!='"')
          continue;
        std::filesystem::path file=name.substr(1,name.size()-2);
        if (directive=="#include")
          file=std::filesystem::path(path).parent_path()/file;
        const auto target=file.lexically_normal().generic_string();
        if (!target.ends_with(".inc") && !target.ends_with(".UHPP"))
          continue;
        Require(dvd.contains(target),"Missing "+target+" included from "+path);
        ++includes;
      } else if (directive=="%macro" || directive=="%imacro" || directive=="#define") {
        name=name.substr(0,name.find('('));
        auto [it,added]=macros.emplace(name,path+","+std::to_string(line));
        if (!added)
          it->second.clear();
      }
    }
  }
  for (const auto &[name,site]:macros) {
    const auto *found=DocSymbolFind(symbols.data(),symbols.size(),name.c_str());
    if (site.empty()) {
      Require(!found,"Ambiguous native macro link for "+name);
      continue;
    }
    Require(found,"Missing native macro link for "+name);
    const std::string_view rest(found,symbols.data()+symbols.size()-found);
    const auto actual=rest.substr(0,rest.find('\n'));
    if (name=="PUSH_C_REGS" || name=="POP_C_REGS")
      Require(actual.starts_with("Kernel/KernelA.HH,"),"Lost HolyC definition for "+name);
    else {
      Require(actual==site,"Wrong macro definition for "+name+", expected "+site);
      ++links;
    }
  }
  Require(macros.contains("AMATH_INVERSE") && macros.contains("KCFG_FIELD") &&
          macros.contains("KERNEL_EXPORT"),"Missing native macro sources");
  std::cout<<"Verified "<<links<<" native macro links and "<<includes<<" native includes\n";
}
