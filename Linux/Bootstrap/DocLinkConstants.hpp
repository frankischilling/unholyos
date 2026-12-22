#pragma once

#include <charconv>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>

// Compare integer literals by value and scaled dimensions by their tokens.
// Ambiguous declarations keep their original source link.
struct CDocConstants
{
  struct CValue {
    std::string value;
    unsigned line;
  };
  std::map<std::pair<std::string,std::string>,CValue> native;
  std::map<std::pair<std::string,unsigned>,std::string> defines;

  static std::string_view Trim(std::string_view s)
  {
    constexpr auto space=" \t\r";
    const auto start=s.find_first_not_of(space);
    return start==s.npos ? std::string_view{} :
           s.substr(start,s.find_last_not_of(space)-start+1);
  }

  static bool Literal(std::string_view s,uint64_t &number)
  {
    s=Trim(s);
    const bool hex=s.starts_with("0x") || s.starts_with("0X");
    if (hex)
      s.remove_prefix(2);
    else if (s.size()>1 && s.front()=='0')
      return false;
    if (s.empty())
      return false;
    const auto end=s.data()+s.size();
    const auto result=std::from_chars(s.data(),end,number,hex ? 16 : 10);
    return result.ec==std::errc{} && result.ptr==end;
  }

  // Both languages group factor * dimension / divisor from the left.
  // Keep the operands in order and never evaluate an unknown identifier.
  static std::string Scale(std::string_view text)
  {
    text=Trim(text);
    if (text.starts_with('(') && text.ends_with(')'))
      text=text.substr(1,text.size()-2);
    const auto mul=text.find('*'),div=text.find('/');
    if (mul==text.npos || div==text.npos || mul>=div)
      return {};
    const auto name=Trim(text.substr(mul+1,div-mul-1));
    uint64_t factor,divisor;
    if (name.empty() || (name.front()>='0' && name.front()<='9') ||
        name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")!=name.npos ||
        !Literal(text.substr(0,mul),factor) || !Literal(text.substr(div+1),divisor) || !divisor)
      return {};
    return std::to_string(factor)+"*"+std::string(name)+"/"+std::to_string(divisor);
  }

  void Define(const std::string &file,unsigned line,std::string_view text)
  {
    uint64_t value;
    if (Literal(text,value))
      defines.emplace(std::pair{file,line},std::to_string(value));
    else if (auto scale=Scale(text);!scale.empty())
      defines.emplace(std::pair{file,line},std::move(scale));
  }

  // Called on comment-stripped lines at the same time as the record scan.
  // Accept simple anonymous enums and lists of integer constexpr declarations.
  struct CScan {
    bool enumeration=false,more=false,need_brace=false;
    uint64_t ordinal=0;
    void Read(CDocConstants &index,const std::string &path,unsigned line,std::string_view row)
    {
      if (!more && !need_brace) {
        if (row.starts_with("static "))
          row.remove_prefix(7);
        enumeration=row.starts_with("enum");
        if (enumeration)
          row=Trim(row.substr(4));
        else if (row.starts_with("constexpr "))
          row=Trim(row.substr(10));
        else
          return;
        if (!enumeration || row.starts_with(':')) {
          if (enumeration)
            row=Trim(row.substr(1));
          const auto end=row.find_first_of(" \t\r{");
          const auto type=row.substr(0,end);
          if (type!="int64_t" && type!="uint64_t" && type!="uint8_t" &&
              type!="unsigned" && type!="int" && type!="size_t")
            return;
          row=end==row.npos ? std::string_view{} : Trim(row.substr(end));
        }
        need_brace=enumeration;
        ordinal=0;
      }
      more=false;
      row=Trim(row);
      if (need_brace) {
        if (row.empty())
          return;
        need_brace=false;
        if (!row.starts_with('{'))
          return;
        row=Trim(row.substr(1));
      }
      while (!row.empty()) {
        const auto end=row.find_first_of(",;}");
        auto item=Trim(row.substr(0,end));
        if (item.empty())
          return;
        const auto equal=item.find('=');
        auto name=Trim(item.substr(0,equal));
        if (name.empty() || name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")!=name.npos)
          return;
        std::string value;
        if (equal!=item.npos) {
          const auto rhs=item.substr(equal+1);
          if (!Literal(rhs,ordinal)) {
            if (enumeration || (value=Scale(rhs)).empty())
              return;
          }
        } else if (!enumeration)
          return;
        if (value.empty())
          value=std::to_string(ordinal);
        auto [it,added]=index.native.try_emplace(std::pair{path,std::string(name)},
                                                 CValue{std::move(value),line});
        if (!added)
          it->second.line=0;
        ++ordinal;
        if (end==row.npos) {
          more=enumeration;
          return;
        }
        if (row[end]!=',')
          return;
        row=Trim(row.substr(end+1));
      }
      more=true;
    }
  };

  bool SameValue(const std::string &file,unsigned line,
                 const std::string &other,unsigned other_line) const
  {
    const auto a=defines.find({file,line}),b=defines.find({other,other_line});
    return a!=defines.end() && b!=defines.end() && a->second==b->second;
  }

  bool Resolve(const std::string &name,std::string &file,unsigned &line) const
  {
    auto original=defines.find({file,line});
    if (original==defines.end())
      return false;
    constexpr std::string_view prefix="Doc/Source/";
    const auto base=file.substr(prefix.size(),file.size()-prefix.size()-3);
    // Shared declarations for these implementations live in subsystem headers.
    static const std::map<std::string,std::string> headers{
        {"Kernel/KCfg","Kernel/KCfgImage"},
        {"Compiler/BackFA","Compiler/CompilerB"},
        {"Compiler/BackLib","Compiler/CompilerB"},
        {"Compiler/CInit","Compiler/CompilerA"},
        {"Compiler/OptLib","Compiler/CompilerB"},
        {"Adam/DolDoc/DocLink","Adam/DolDoc/DolDoc"}};
    const auto header=headers.find(base);
    const auto impl=native.find({base+".UCPP",name});
    const auto decl=native.find({(header==headers.end()?base:header->second)+".UHPP",name});
    if (impl!=native.end() && decl!=native.end())
      return false;
    const auto entry=impl!=native.end() ? impl : decl;
    if (entry==native.end() || !entry->second.line || entry->second.value!=original->second)
      return false;
    file=entry->first.first;
    line=entry->second.line;
    return true;
  }
};
