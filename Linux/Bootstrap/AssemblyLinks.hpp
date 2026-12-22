#pragma once

#include "RedSeaMedia.hpp"
#include <sstream>

// Derive the expected editor positions from the sources on the DVD,
// independently of the host indexer and the generated Symbols.TXT.
struct CAssemblyLinks
{
  struct CSite
  {
    std::string file;
    unsigned line;
    std::string label;
  };
  std::map<std::string,CSite> sites;
  std::set<std::string> bodies;

  explicit CAssemblyLinks(const RedSeaMedia::CFiles &dvd)
  {
    for (const auto &[path,packed]:dvd) {
      const auto file=RedSeaMedia::SourceName(path);
      if (!file.ends_with(".asm") && file!="Kernel/KernelA.inc")
        continue;
      const auto bytes=RedSeaMedia::Expand(path,packed);
      std::istringstream input(std::string(bytes.begin(),bytes.end()));
      std::string row;
      for (unsigned line=1;std::getline(input,row);line++) {
        if (row.ends_with('\r'))
          row.pop_back();
        if (file=="Kernel/KernelA.inc") {
          for (const std::string prefix:{"HC_ENTRY_","HC_RETURN_","HC_RETURN_U8_"})
            if (row==prefix+"%+%%argc:")
              for (unsigned argc=0;argc<=12;argc++)
                sites.emplace(prefix+std::to_string(argc),CSite{file,line,row});
          continue;
        }
        if (row.find("_IMPORT")==row.npos)
          continue;
        std::istringstream fields(row);
        std::string macro,name;
        if (!(fields>>macro) || (macro!="SPRITE_DRAW_IMPORT" && macro!="COMPILER_IMPORT"))
          continue;
        std::getline(fields>>std::ws,name,',');
        // These imports share the exact spelling of a C++ definition.
        if (name.ends_with("Cpp") || name=="MakeAdam" || name=="MakeHome" ||
            name=="DocDump" || name=="ExeCmdLineRun")
          bodies.insert(name);
        else
          sites.emplace(name,CSite{file,line,name});
      }
    }
    RedSeaMedia::Require(sites.size()==180 && bodies.size()==31,
                         "Unexpected assembly import or frame count");
  }
};
