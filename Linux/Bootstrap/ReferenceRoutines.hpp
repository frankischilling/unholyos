#pragma once

#include "../BootMedia.hpp"
#include "ReferenceProjects.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <string>

namespace ReferenceRoutines
{
namespace fs=std::filesystem;

struct CRoutine
{
  std::string path,name;
  size_t line;
  std::string label{};
};

struct CToken
{
  std::string_view text;
  size_t line;
};

static bool NameChar(unsigned char ch)
{
  return ch=='_' || std::isalnum(ch);
}

// A definition has an argument list followed by a body. Prototypes,
// comments, character constants and quoted programs have no body here.
// The first zero byte ends the text before any DolDoc attachments.
static std::vector<CToken> Tokens(std::string_view src)
{
  std::vector<CToken> result;
  size_t line=1;
  unsigned comment=0;
  for (size_t i=0;i<src.size() && src[i];) {
    char ch=src[i];
    auto pair=src.substr(i,2);
    if (ch=='\n') {
      line++;
      i++;
    } else if (pair=="/*") {
      comment++;
      i+=2;
    } else if (comment) {
      if (pair=="*/") {
        comment--;
        i+=2;
      } else
        i++;
    } else if (pair=="//") {
      while (i<src.size() && src[i] && src[i]!='\n') i++;
    } else if (ch=='"' || ch=='\'') {
      i++;
      while (i<src.size() && src[i]) {
        if (src[i]==ch) {
          i++;
          break;
        }
        if (src[i]=='\\' && i+1<src.size()) i++;
        if (src[i++]=='\n') line++;
      }
    } else if (std::isspace(static_cast<unsigned char>(ch)))
      i++;
    else {
      const size_t start=i++;
      if (NameChar(ch))
        while (i<src.size() && NameChar(src[i])) i++;
      result.push_back({src.substr(start,i-start),line});
    }
  }
  return result;
}

static void Definitions(std::vector<CRoutine> &functions,const std::string &path,
                        const std::vector<CToken> &tokens)
{
  for (size_t i=1;i+3<tokens.size();i++) {
    const auto [name,line]=tokens[i];
    if (!NameChar(name.front()) || tokens[i+1].text!="(" ||
        name=="if" || name=="for" || name=="while" || name=="switch")
      continue;
    size_t type=i;
    while (type && tokens[type-1].text=="*") type--;
    if (!type) continue;
    const auto t=tokens[type-1].text;
    if (!(t.starts_with("C") || t=="Bool" || t=="F64" || t=="F64i" ||
          (t.size()>1 && (t[0]=='I' || t[0]=='U') && t[1]>='0' && t[1]<='9')))
      continue;
    int depth=1;
    size_t j=i+2;
    while (depth && j<tokens.size()) {
      const auto token=tokens[j++].text;
      if (token=="(") depth++;
      if (token==")") depth--;
    }
    if (j<tokens.size() && tokens[j].text=="{")
      functions.push_back({path,std::string(name),line});
  }
}

struct CProject
{
  std::vector<CRoutine> functions,assembly;
};

static CProject Routines(const fs::path &root)
{
  CProject project;
  for (auto dir:{"Kernel","Compiler","Adam"})
    for (auto &entry:fs::recursive_directory_iterator(root/dir)) {
      const auto path=entry.path().lexically_relative(root).generic_string();
      if (!path.ends_with(".HC") && !path.ends_with(".HH")) continue;
      if (std::any_of(std::begin(ReferenceProjects::variants),std::end(ReferenceProjects::variants),
                      [&](auto &v) { return path==v.old_name; })) continue;
      const auto file=FileRead(entry.path());
      auto tokens=Tokens({reinterpret_cast<const char *>(file.data()),file.size()});
      Definitions(project.functions,path,tokens);
      for (size_t i=0;i+4<tokens.size();i++) {
        if (tokens[i].text!="_extern") continue;
        size_t j=i+2;
        while (j<tokens.size() && tokens[j].text!=";" && tokens[j].text!="(") j++;
        // KernelB.HH declares SYS_EXTERN_TABLE as I64 (**ext)(...).
        // The table and other exported data are not callable entries.
        if (j+1>=tokens.size() || tokens[j].text!="(" || tokens[j+1].text=="*")
          continue;
        project.assembly.push_back({path,std::string(tokens[j-1].text),
                                    tokens[i].line,std::string(tokens[i+1].text)});
      }
    }
  return project;
}
}
