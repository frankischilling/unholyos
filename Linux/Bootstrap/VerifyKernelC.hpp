#pragma once

#include <map>
#include <sstream>
#include <string>
#include <string_view>

// The assembly name and the HolyC spelling can both point to one data slot.
// Accept the other spelling only when the export expressions match exactly.
static bool KernelAliasLine(std::string_view name,std::string_view line)
{
  static const std::map<std::string_view,std::string_view> addresses{
#define KERNEL_EXPORT(label,value) {label,#value},
#include "../../Kernel/KLoadExports.inc"
#undef KERNEL_EXPORT
  };
  auto found=addresses.find(name);
  if (found==addresses.end())
    return false;
  constexpr std::string_view ident=
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_";
  for (auto start=line.find_first_of(ident);start!=line.npos;) {
    const auto end=line.find_first_not_of(ident,start);
    const auto alias=addresses.find(line.substr(start,end-start));
    if (alias!=addresses.end() && alias!=found && alias->second==found->second)
      return true;
    start=line.find_first_of(ident,end);
  }
  return false;
}

// Read the declaration heads on the DVD. Argument lists can contain
// callbacks and defaults, so only the name before the first '(' counts.
// Function pointer variables in KernelC.HH use (*name) instead.
static void VerifyKernelC(const std::string &holyc,const std::string &native)
{
  using Names=std::map<std::string,size_t>;
  Names functions,globals;
  size_t position=0,routines=0,variables=0;
  auto visit=[&](const std::string &name,bool function,const std::string &label,
                 bool reference) {
    auto &names=function ? functions : globals;
    if (!reference) {
      names.try_emplace(name,++position);
      return;
    }
    static const std::map<std::string,std::string> adapters{
        {"AMAlloc","AMAllocOrThrowCpp"},{"throw","ThrowCpp"}};
    auto found=names.find(name);
    if (function && found==names.end()) found=names.find(name+"Cpp");
    if (function && found==names.end()) found=names.find(name+"HC");
    if (found==names.end() && !label.empty()) found=names.find(label);
    if (found==names.end() && adapters.contains(name)) found=names.find(adapters.at(name));
    Require(found!=names.end(),"Missing KernelC declaration for "+name);
    Require(found->second>position,"KernelC declaration out of order for "+name);
    position=found->second;
    if (function) routines++;
    else variables++;
  };
  for (bool reference:{false,true}) {
    position=0;
    std::istringstream input(reference ? holyc : native);
    for (std::string row;std::getline(input,row);) {
      // A CRLF blank line would consume the next declaration as array data.
      if (row.ends_with('\r'))
        row.pop_back();
      if (row.empty() || row.find_first_of(" \t/#{}")==0 || row.starts_with("struct "))
        continue;
      std::string label;
      if (reference) {
        const auto start=row.find("extern ");
        if (start==row.npos)
          continue;
        if (start && row[start-1]=='_') {
          std::istringstream fields(row.substr(start+7));
          fields>>label;
          if (fields.eof())
            Require(bool(std::getline(input,row)),"Incomplete KernelC alias "+label);
        }
      } else if (row.starts_with("alignas("))
        row.erase(0,row.find(')')+1);
      auto end=row.find('(');
      if (end!=row.npos) {
        if (row.compare(end,2,"(*")==0)
          visit(row.substr(end+2,row.find(')',end)-end-2),false,label,reference);
        else {
          const auto begin=row.find_last_of(" \t*",end)+1;
          visit(row.substr(begin,end-begin),true,label,reference);
        }
        continue;
      }
      // Several bitmap arrays share one declaration across multiple lines.
      while (row.find(';')==row.npos) {
        std::string more;
        Require(bool(std::getline(input,more)),"Incomplete KernelC data declaration");
        row+=" "+more;
      }
      for (size_t at=0;at<row.size();) {
        const auto delim=row.find_first_of(",;",at);
        end=std::min(delim,row.find('[',at));
        const auto begin=row.find_last_of(" \t*,",end-1)+1;
        visit(row.substr(begin,end-begin),false,label,reference);
        if (row[delim]==';') break;
        at=delim+1;
      }
    }
  }
  Require(routines==441 && variables==58,"Unexpected KernelC declaration count");
  std::cout<<"Verified "<<routines<<" KernelC routine names and "<<variables
           <<" globals in reference order\n";
}
