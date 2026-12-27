#pragma once

#include "BootMedia.hpp"

#include <string>
#include <string_view>

// Compile the optional HolyC sources before the shared probes on the stock DVD.
inline std::string ReferenceStorageSource(std::string_view probe)
{
  auto source=[](const char *name) {
    auto bytes=FileRead(std::filesystem::path("Linux/Fixtures")/name);
    return std::string(bytes.begin(),bytes.end());
  };
  if (probe=="doc-load-state")
    return "#include \"::/Adam/Opt/Utils/LinkChk\"\n"+source("DocLoadStateProbe.HC");
  if (probe=="utility-files") {
    std::string includes;
    // DocLoadStateProbe loads LinkChk first on the reference DVD.
    for (auto name:{"Diff","LineRep","Find","StrUtils","DocUtils",
                   "ToDolDoc","ToTXT","Merge"})
      includes+="#include \"::/Adam/Opt/Utils/"+std::string(name)+"\"\n";
    return includes+source("UtilityFiles.HC");
  }
  if (probe=="kernel-choices")
    return source("DocLinkSources/Kernel/KCfg.HC")+"\n"+source("KCfgChoices.HC");
  if (probe=="dictionary-errors") {
    // Keep Terry A. Davis's definitions and call sequence. The fixture
    // selects a scratch RAM drive before calling ACDictGen.
    auto dictionary=source("ACDictGen.HC");
    constexpr std::string_view cd="Cd(__DIR__);";
    auto at=dictionary.rfind(cd);
    if (at==dictionary.npos)
      throw std::runtime_error("Missing dictionary generator startup");
    dictionary.replace(at,cd.size(),"U0 ACDictGen() {");
    return dictionary+"\n}\n"+source("DictionaryErrors.HC");
  }
  throw std::runtime_error("Unknown storage probe");
}
