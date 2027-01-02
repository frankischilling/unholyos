#include "AssemblyEntry.hpp"
#include "DocBindings.hpp"
#include "DocLinkConstants.hpp"
#include "RandomEntry.hpp"
#include "RedSeaMedia.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fs=std::filesystem;

struct CSourceLink
{
  std::string file;
  unsigned line;
  unsigned rank;
  bool ambiguous=false;
};

template<class T,class K>
static void AddSymbol(T &symbols,const K &key,const std::string &file,unsigned line,unsigned rank)
{
  auto [symbol,added]=symbols.try_emplace(key,CSourceLink{file,line,rank});
  if (!added && symbol->second.rank<rank)
    symbol->second={file,line,rank};
  else if (!added && symbol->second.rank==rank)
    symbol->second.ambiguous=true;
}

static void EmitTopic(std::ostream &out,std::string_view name,
                      std::string_view file,unsigned line)
{
  if (name.find_first_of("$\"\\\r\n")!=name.npos)
    throw std::runtime_error("Invalid link index name in "+std::string(file));
  out<<"$LK,\""<<name<<"\",A=\"FL:::/"
     <<file<<','<<line<<"\"$\n";
}

static void LoadAnchors(const fs::path &list,const fs::path &root,
                        std::map<std::string,CSourceLink> &symbols)
{
  std::ifstream index(list);
  if (!index)
    throw std::runtime_error("Could not open "+list.string());
  std::set<std::string> names;
  std::string row;
  while (std::getline(index,row)) {
    if (row.ends_with('\r'))
      row.pop_back();
    const auto first=row.find('\t'),second=row.find('\t',first+1);
    if (!first || first==row.npos || second==row.npos ||
        second==first+1 || second+1==row.size())
      throw std::runtime_error("Invalid documented source anchor: "+row);
    const auto name=row.substr(0,first),file=row.substr(first+1,second-first-1);
    const auto needle=row.substr(second+1);
    if (!names.insert(name).second)
      throw std::runtime_error("Duplicate documented source anchor: "+name);
    constexpr std::string_view prefix="Doc/Source/";
    std::ifstream source(file.starts_with(prefix) ? root/file.substr(prefix.size())
                                                 : fs::path(file),std::ios::binary);
    if (!source)
      throw std::runtime_error("Missing source for "+name+" in "+file);
    unsigned line=0;
    std::string text;
    for (unsigned current=1;std::getline(source,text);current++) {
      const auto nul=text.find('\0');
      if (nul!=text.npos)
        text.resize(nul);
      if (text.find(needle)!=text.npos) {
        if (line)
          throw std::runtime_error("Ambiguous source anchor for "+name+" in "+file);
        line=current;
      }
      if (nul!=text.npos)
        break;
    }
    if (!line)
      throw std::runtime_error("Missing source anchor for "+name+" in "+file);
    symbols.insert_or_assign(name,CSourceLink{file,line,0});
  }
}

// Keep strings intact for #help_index. A comment can contain an entire
// example program, including directives and routines at the left margin.
static int StripComments(std::string &row,unsigned &block,bool holyc=false)
{
  // A trailing CR prevents whole-line matches on single-line definitions.
  if (row.ends_with('\r'))
    row.pop_back();
  int braces=0;
  char quote=0;
  for (size_t i=0;i<row.size();i++) {
    const char ch=row[i],next=row[i+1];
    if (block) {
      row[i]=' ';
      if (ch=='*' && next=='/') {
        row[++i]=' ';
        block--;
      } else if (holyc && ch=='/' && next=='*') {
        // Compiler/Lex.HC keeps a depth counter at lex_check_comment.
        row[++i]=' ';
        block++;
      }
    } else if (quote) {
      if (ch=='\\')
        i++;
      else if (ch==quote)
        quote=0;
    } else if (ch=='"' || ch=='\'')
      quote=ch;
    else if (ch=='/' && next=='/') {
      row.resize(i);
      break;
    } else if (ch=='/' && next=='*') {
      row[i]=' ';
      row[++i]=' ';
      block=1;
    } else
      braces+=(ch=='{')-(ch=='}');
  }
  return braces;
}

using CDefinitions=std::map<std::pair<std::string,std::string>,CSourceLink>;
using CNames=std::map<std::string,CSourceLink>;

static void NativeMacro(CNames &macros,const std::string &path,unsigned line,
                        const std::string &row)
{
  static const std::regex directive(
      R"(^\s*(?:#\s*define|%i?macro)\s+([A-Za-z_]\w*)(?=[\s(]|$))");
  std::smatch match;
  if (std::regex_search(row,match,directive))
    AddSymbol(macros,match[1].str(),path,line,0);
}

// Keep the line with the name only after finding the opening brace.
static void NativeTypes(const std::string &path,CDocConstants &constants,
                        CNames &records,CNames &names,CNames &aliases)
{
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Could not open "+path);
  static const std::regex record(
      R"(^(?:struct|union|class)\s+(?:(?:\[\[.*?\]\]|alignas\([^)]+\)|)"
      R"(__attribute__\(\(packed\)\))\s+)*(C\w+)\s*)"
      R"((?::\s*(?:(?:public|protected|private)\s+)?C\w+\s*)?(\{.*)?$)");
  static const std::regex using_type(R"(^using\s+([A-Za-z_]\w*)\s*=)");
  static const std::regex typedef_type(
      R"(^typedef\s+\w+\s+([A-Za-z_]\w*)\s*(?:__attribute__\s*\(.*\)\s*)?;\s*$)");
  static const std::regex primitive(R"((?:[IU](?:0|8|16|32|64)|F64))");
  static const std::regex enumeration(
      R"(^enum\s+(?:(?:class|struct)\s+)?([A-Za-z_]\w*)\s*(?::\s*\w+\s*)?(\{.*)?$)");
  unsigned block=0;
  bool is_record=false;
  std::string row,name;
  unsigned start=0;
  CDocConstants::CScan scan;
  for (unsigned line=1;std::getline(in,row);line++) {
    StripComments(row,block);
    scan.Read(constants,path,line,row);
    const auto pos=row.find_first_not_of(" \t\r");
    if (pos==row.npos)
      continue;
    std::smatch match;
    if ((row.starts_with("using") && std::regex_search(row,match,using_type)) ||
        (row.starts_with("typedef") && std::regex_match(row,match,typedef_type))) {
      // Local spellings of HolyC primitives belong to the language.
      if (!std::regex_match(match[1].str(),primitive))
        AddSymbol(aliases,match[1].str(),path,line,0);
      name.clear();
      continue;
    }
    const bool is_enum=row.starts_with("enum");
    if (std::regex_match(row,match,is_enum ? enumeration : record)) {
      is_record=!is_enum;
      name=match[1].str();
      start=line;
      if (!match[2].matched)
        continue;
    } else if (row[pos]!='{')
      name.clear();
    if (name.empty())
      continue;
    // Only records can supply the layout for a HolyC class. Exact native
    // names must also be unique across implementation files.
    if (is_record)
      AddSymbol(records,name,path,start,0);
    AddSymbol(names,name,path,start,0);
    name.clear();
  }
}

// DefineLoad, DefineLstLoad and DefinePrint store a caller address. Link to
// the literal name when that address has no source map.
static void DefineCall(CNames &names,const std::string &path,unsigned line,
                       const std::string &row,bool &continued,bool native)
{
  if (!continued && row.find("Define")==row.npos)
    return;
  static const std::regex cpp(R"(^\s*(?:CDefineListInit\{|(?:if \(!|return |!)?Define(?:Load|LstLoad|Print)(?:Cpp)?\()\s*)");
  static const std::regex hc(R"(^\s*Define(?:LstLoad|Print)\(\s*)");
  static const std::regex literal(R"def(^\s*"([A-Za-z_]\w*)"\s*,)def");
  std::smatch match;
  auto first=row.begin();
  if (!continued) {
    if (!std::regex_search(row,match,native ? cpp : hc))
      return;
    first=match[0].second;
    if (first==row.end()) {
      continued=true;
      return;
    }
  } else if (row.find_first_not_of(" \t\r")==row.npos)
    return;
  continued=false;
  if (std::regex_search(first,row.end(),match,literal))
    AddSymbol(names,match[1].str(),path,line,0);
}

// Several translations split one HolyC file across multiple native files.
// Keep these matches local to the original file, including private helpers.
static std::string OriginalSource(const std::string &path)
{
  static const std::map<std::string_view,std::string_view> parts{
      {"Adam/DolDoc/DocCodeToolsLex","Adam/DolDoc/DocCodeTools"},
      {"Adam/DolDoc/DocDblBufOps","Adam/DolDoc/DocDblBuf"},
      {"Adam/DolDoc/DocFileLines","Adam/DolDoc/DocFile"},
      {"Adam/DolDoc/DocFileStream","Adam/DolDoc/DocFile"},
      {"Adam/DolDoc/DocGetStr","Adam/DolDoc/DocGet"},
      {"Adam/DolDoc/DocHex","Adam/DolDoc/DocPutS"},
      {"Adam/DolDoc/DocPlainFlags","Adam/DolDoc/DocPlain"},
      {"Adam/DolDoc/DocPopUpGet","Adam/DolDoc/DocPopUp"},
      {"Adam/DolDoc/DocPutSExtras","Adam/DolDoc/DocPutS"},
      {"Adam/MenuParse","Adam/Menu"},
      {"Adam/WinRegistry","Adam/Win"},
      {"Compiler/CHashSize","Compiler/CHash"},
      {"Kernel/BlkDev/DskCDDVDImage","Kernel/BlkDev/DskCDDVD"}};
  auto base=path.substr(0,path.rfind('.'));
  if (auto part=parts.find(base);part!=parts.end())
    base=part->second;
  return "Doc/Source/"+base+".HC";
}

using CGuestCalls=std::map<std::pair<std::string,unsigned>,std::string>;

struct CAssemblyCalls
{
  CGuestCalls guests,cpp;
};

// HC_KERNEL_FRAMES exports one entry and two returns per argument count.
// The three instruction sequences have separate labels in KernelA.inc.
static void KernelFrames(const std::string &path,CNames &names)
{
  std::ifstream in(path);
  const std::regex count(R"(^\s*%define\s+HC_KERNEL_ARGS\s+([0-9]+)\s*$)");
  const std::regex label(R"(^\s*(HC_ENTRY_|HC_RETURN_|HC_RETURN_U8_)%\+%%argc:)");
  const std::regex invoke(R"(^\s*(?:HC_(?:INVOKE|COMMAND|PRINT)_ENTRY\s+(HC_\w+)\s*,|(HC_INVOKE_LEAVE|HC_JOIN_1):))");
  std::map<std::string,unsigned> labels;
  std::string row;
  unsigned long limit=0;
  for (unsigned line=1;std::getline(in,row);line++) {
    if (const auto comment=row.find(';');comment!=row.npos)
      row.resize(comment);
    std::smatch match;
    if (std::regex_search(row,match,label))
      labels.emplace(match[1].str(),line);
    else if (std::regex_search(row,match,invoke))
      AddSymbol(names,match[1].matched?match[1].str():match[2].str(),path,line,0);
    else if (std::regex_match(row,match,count))
      limit=std::stoul(match[1].str());
  }
  // RET encodes the stack adjustment in bytes as a 16-bit immediate.
  if (!limit || limit>65535/8 || labels.size()!=3)
    throw std::runtime_error("Invalid HolyC frame table in "+path);
  for (const auto &[prefix,line]:labels)
    for (unsigned argc=0;argc<=limit;argc++)
      AddSymbol(names,prefix+std::to_string(argc),path,line,0);
}

// GLOBAL only declares the name. Send the editor to the label or to the
// macro call that emits it, even when GLOBAL follows the definition.
static void NativeAssembly(const std::string &path,CNames &names,CNames &imports,
                           CAssemblyCalls &calls,CNames &local,CDocConstants &values,
                           CNames &macros,CNames &bodies)
{
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Could not open "+path);
  static const std::regex global(R"(^\s*GLOBAL\s+(.+))");
  static const std::regex identifier(R"((?:^|,)\s*([A-Za-z_]\w*)\s*(?=[:,]|$))");
  static const std::regex label(R"(^\s*([A-Za-z_]\w*)\s*:)");
  static const std::regex define(R"(^\s*%define\s+([A-Za-z_]\w*)\s+\S)");
  static const std::regex undef(R"(^\s*%undef\s+([A-Za-z_]\w*)\b)");
  static const std::regex equ(R"(^\s*([A-Za-z_]\w*)\s+EQU\s+\S)");
  static const std::regex init(
      R"(^\s*KCFG_INIT_BYTE\s+([A-Za-z_]\w*)\s*,\s*([A-Za-z_]\w*)\s*,)");
  std::set<std::string> exports,scoped;
  std::vector<std::pair<std::string,unsigned>> definitions;
  std::vector<std::pair<std::string,unsigned>> constants;
  bool macro=false;
  std::string row;
  for (unsigned line=1;std::getline(in,row);line++) {
    if (const auto comment=row.find(';');comment!=row.npos)
      row.resize(comment);
    const auto start=row.find_first_not_of(" \t");
    if (start==row.npos)
      continue;
    std::smatch match;
    if (row[start]=='%') {
      const auto token=std::string_view(row).substr(start,row.find_first_of(" \t\r",start)-start);
      if (token=="%macro" || token=="%imacro") {
        NativeMacro(macros,path,line,row);
        macro=true;
      } else if (token=="%endmacro")
        macro=false;
      // SndMath aliases memory operands with %define. They have no
      // independent value outside the routine that sets up the registers.
      else if (!macro && token=="%define" && row.find('[')==row.npos &&
               std::regex_search(row,match,define)) {
        constants.emplace_back(match[1].str(),line);
        if (path=="Kernel/KernelA.inc")
          values.Define(path,line,std::string_view(row).substr(match.position(1)+match.length(1)));
      } else if (!macro && token=="%undef" && std::regex_search(row,match,undef))
        scoped.insert(match[1].str());
      continue;
    }
    if (macro)
      continue;
    if (row.find("EQU")!=row.npos && std::regex_search(row,match,equ))
      constants.emplace_back(match[1].str(),line);
    else if (std::regex_search(row,match,global)) {
      const auto list=match[1].str();
      for (std::sregex_iterator i(list.begin(),list.end(),identifier),end;i!=end;++i)
        exports.insert(i->str(1));
    } else if (std::regex_search(row,match,label))
      definitions.emplace_back(match[1].str(),line);
    else if (const auto random=RandomEntry(row);!random.empty()) {
      // RAND_ENTRY emits two global labels at the same instruction.
      for (const char *suffix:{"HC","Cpp"})
        AddSymbol(names,std::string(random)+suffix,path,line,0);
    } else if (std::regex_search(row,match,init)) {
      // KCFG_INIT_BYTE defines a flag and its corresponding value.
      definitions.emplace_back(match[1].str(),line);
      definitions.emplace_back(match[2].str(),line);
    } else if (const auto entry=AssemblyEntry(row);!entry.name.empty()) {
      if (entry.imported) {
        AddSymbol(imports,std::string(entry.name),path,line,0);
        continue;
      }
      if (entry.global)
        exports.emplace(entry.name);
      if (!entry.guest.empty())
        calls.guests.emplace(std::pair{path,line},entry.guest);
      if (!entry.cpp.empty())
        calls.cpp.emplace(std::pair{path,line},entry.cpp);
      definitions.emplace_back(entry.name,line);
    }
  }
  // A NASM constant can name a frame slot inside just one routine.
  // Keep only file-wide definitions and labels with their own spelling.
  for (const auto &[name,line]:constants)
    if (!scoped.contains(name))
      AddSymbol(local,name,path,line,0);
  for (const auto &[name,line]:definitions)
    // BootDVD is a flat binary. Its BDVD labels have no GLOBAL directive.
    if (exports.contains(name) || (path=="Adam/Opt/Boot/BootDVD.asm" && name.starts_with("BDVD_"))) {
      AddSymbol(names,name,path,line,0);
      AddSymbol(bodies,name,path,line,0);
    } else
      AddSymbol(local,name,path,line,0);
}

// The names after a comma can start on another line. Keep the line of
// each declarator and skip quoted text and commas inside its initializer.
static bool HeaderConstants(const std::string &path,CNames &globals,
                            const std::string &row,unsigned line,bool continued)
{
  static const std::regex type(R"(^(?:inline\s+)?constexpr\s+\w+\s+)");
  static const std::regex item(R"(\s*([A-Z][A-Za-z_0-9]*)\s*(?:\[[^\]]*\]\s*)?=)");
  std::smatch match;
  auto cursor=row.begin();
  if (!continued) {
    if ((!row.starts_with("constexpr") && !row.starts_with("inline")) ||
        !std::regex_search(row,match,type))
      return false;
    cursor=match[0].second;
  }
  while (std::regex_search(cursor,row.end(),match,item,std::regex_constants::match_continuous)) {
    AddSymbol(globals,match[1].str(),path,line,0);
    char quote=0;
    unsigned depth=0;
    for (cursor=match[0].second;cursor!=row.end();++cursor) {
      const auto ch=*cursor;
      if (quote) {
        if (ch=='\\' && cursor+1!=row.end()) ++cursor;
        else if (ch==quote) quote=0;
      } else if (ch=='"' || ch=='\'') quote=ch;
      else if (ch=='(' || ch=='{' || ch=='[') ++depth;
      else if (ch==')' || ch=='}' || ch==']') {
        if (!depth) return false;
        --depth;
      } else if (!depth && ch==';') return false;
      else if (!depth && ch==',') break;
    }
    if (cursor==row.end()) return false;
    ++cursor;
    if (std::all_of(cursor,row.end(),[](char c) { return c==' ' || c=='\t'; }))
      return true;
  }
  return false;
}

// Follow comma-separated global names up to the first initializer.
// A comma inside a table or function call belongs to its value.
static void NativeGlobals(const std::string &path,CNames &globals,
                          const std::string &row,unsigned line)
{
  static const std::regex type(
      R"(^(?:extern\s+"C"\s+)?(?:alignas\([\w()]+\)\s+)?(?:constinit\s+)?(?:const\s+)?)"
      R"((?:C\w+|u?int(?:8|16|32|64|ptr)_t|char|bool|double|size_t)\s+)");
  static const std::regex item(
      R"(\s*\**\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*([=;{,]))");
  // KLoadExports gives each table a separate linker name. Only the
  // defining declaration with an initializer supplies a destination.
  static const std::regex binding(
      R"tag(^static\s+(?:const\s+)?\w+\s+\w+\s*\[\]\s+asm\("([A-Za-z_]\w*)"\)\s*[{=])tag");
  std::smatch match;
  if (row.find("asm(")!=row.npos && std::regex_search(row,match,binding)) {
    AddSymbol(globals,match[1].str(),path,line,0);
    return;
  }
  if ((row.starts_with("extern") && row.find_first_of("={")==row.npos) ||
      !std::regex_search(row,match,type))
    return;
  auto cursor=match[0].second;
  while (std::regex_search(cursor,row.end(),match,item,std::regex_constants::match_continuous)) {
    AddSymbol(globals,match[1].str(),path,line,0);
    if (*match[2].first!=',')
      break;
    cursor=match[0].second;
  }
}

// A HolyC adapter can check its arguments before delegating to the native
// routine. Only follow a single call with the same name. Keep wrappers
// with their own control flow or postprocessing as destinations.
static bool ForwardsTo(std::string_view body,std::string_view name)
{
  auto take=[&](std::string_view token) {
    body.remove_prefix(std::min(body.size(),body.find_first_not_of(" \t")));
    if (!body.starts_with(token))
      return false;
    body.remove_prefix(token.size());
    return true;
  };
  auto sequence=[&](std::initializer_list<std::string_view> tokens) {
    const auto before=body;
    for (auto token:tokens)
      if (!take(token)) {
        body=before;
        return false;
      }
    return true;
  };
  auto arguments=[&] {
    if (!take("("))
      return false;
    unsigned depth=1,braces=0;
    while (!body.empty()) {
      const auto ch=body.front();
      body.remove_prefix(1);
      if (ch=='(')
        depth++;
      else if (ch==')' && !--depth)
        return braces==0;
      // InstEntryFind passes a reader as {rip,15}. Reject statement
      // bodies, including lambdas, even inside an argument.
      else if (ch=='{')
        braces++;
      else if (ch=='}') {
        if (!braces)
          return false;
        braces--;
      } else if (ch==';' || ch=='"' || ch=='\'' || ch=='[')
        return false;
    }
    return false;
  };
  // A checked call can defer its exception until the adapter has the
  // result. Follow it only when the adapter returns that result unchanged.
  const bool rethrow=sequence({"bool ","threw",";"});
  if (rethrow || sequence({"uint64_t ","error",";"})) {
    if (!sequence({"const auto ","res","=",name}) || !arguments() ||
        !sequence({";","if","("}))
      return false;
    if (rethrow ? !sequence({"threw",")","RethrowHolyC","(",")"})
                : !sequence({"error",")","RaiseHolyC","(","error",")"}))
      return false;
    return sequence({";","return ","res",";"}) &&
           body.find_first_not_of(" \t")==body.npos;
  }
  // Some DolDoc adapters supply DocPut before checking the document.
  // Other assignments and calls can change the result and stay visible.
  sequence({"if","(","!","doc",")","doc","=","DocPut","(",")",";"});
  if (take("if")) {
    if (!arguments())
      return false;
    if (!take("return nullptr;") && !take("return false;") && !take("return;"))
      take("return 0;");
  }
  sequence({"CDocLock ","lock","(","*","doc",")",";"});
  // FunSegFind supplies a local offset when the caller omits the output.
  sequence({"uint64_t","unused",";"});
  // DocReadGuestCpp passes its adapter frame to the reader for PrintErr.
  sequence({"const auto ","caller","=","CDiagnosticCaller::Adapter","(",
            "__builtin_frame_address","(","0",")",")",";"});
  const bool result=take("return ");
  // Accept a pointer or signature check before a call that returns
  // nullptr on failure. A conditional inside the argument list is local
  // to the call, as in FunSegFind.
  const auto question=body.find('?');
  const bool nullable=result && question<body.find('(');
  if (nullable) {
    static const std::regex guard(
        R"(^\s*[A-Za-z_]\w*(?:(?:\.|->)\w+)*(?:\s*&&\s*\w+->\w+\s*==\s*\w+)?\s*$)");
    if (!std::regex_match(body.begin(),body.begin()+question,guard))
      return false;
    body.remove_prefix(question+1);
  }
  if (result && !nullable)
    sequence({"doc","&&"});
  const bool cast=result && sequence({"const_cast","<","char","*",">","("});
  return take(name) && arguments() && (!cast || take(")")) &&
         (!nullable || sequence({":","nullptr"})) && take(";") &&
         body.find_first_not_of(" \t")==body.npos;
}

// A default argument such as CExeFrame frame={} can span the next
// line of a declaration. Only a brace outside the parameters starts a body.
static size_t NativeSignatureEnd(std::string_view row,unsigned &depth)
{
  char quote=0;
  for (size_t i=0;i<row.size();i++) {
    const char ch=row[i];
    if (quote) {
      if (ch=='\\')
        i++;
      else if (ch==quote)
        quote=0;
    } else if (ch=='"' || ch=='\'')
      quote=ch;
    else if (ch=='(')
      depth++;
    else if (ch==')' && depth)
      depth--;
    else if (!depth && (ch=='{' || ch=='}' || ch==';'))
      return i;
  }
  return row.npos;
}

// Match routines and record instances within the original source file.
// A private definition in another translation unit is a different link.
static void NativeDefinitions(const std::string &path,CDefinitions &definitions,CNames &names,
                              CNames &globals,CGuestCalls &forwarders,CNames &macros,CNames &bodies)
{
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Could not open "+path);
  static const std::regex signature(
      R"(^(?:\[\[.*?\]\]\s+)*(?!struct\b|union\b|class\b)(?:extern\s+"C"\s+[^;{}(]*|)"
      R"((?:static\s+)?(?:inline\s+)?(?:__attribute__\(\(\w+\)\)\s+)?)"
      R"((?:constexpr\s+)?(?:const\s+)?[A-Za-z_]\w*))"
      R"([\t *&]+([A-Za-z_]\w*)\s*\()");
  static const std::regex instance(R"(^C\w+\s+([A-Za-z_]\w*)\s*;\s*$)");
  // KDefine puts the return type and the function name on separate lines.
  static const std::regex result(R"(^extern\s+"C"\s+[^;{}()]+[\w*&]\s*$)");
  static const std::regex next_name(R"(^\s*([A-Za-z_]\w*)\s*\()");
  bool pending_result=false,more_constants=false,local=false;
  // InsReg writes HolyC definitions into the registry as format strings.
  static const std::regex generated(R"hc(^\s*"\\n#define\s+([A-Za-z_]\w*)\s+.*\\n"\s*$)hc");
  int namespace_depth=0;
  const bool implementation=path.ends_with(".UCPP");
  const auto original=OriginalSource(path);
  unsigned block=0;
  bool continued=false;
  std::string row,name,adapter,body;
  unsigned start=0,rank=0,adapter_line=0,parameters=0;
  auto record=[&](const std::string &stem,unsigned line,std::string_view text) {
    if (ForwardsTo(text,stem))
      forwarders.emplace(std::pair{path,line},stem);
    else if (stem.ends_with("Guest")) {
      const auto base=stem.substr(0,stem.size()-5);
      if (!base.empty() && ForwardsTo(text,base))
        forwarders.emplace(std::pair{path,line},base);
    }
  };
  for (unsigned line=1;std::getline(in,row);++line) {
    const int braces=StripComments(row,block);
    if (row.find('#')!=row.npos) {
      NativeMacro(macros,path,line,row);
      std::smatch literal;
      if (implementation && std::regex_match(row,literal,generated))
        AddSymbol(names,literal[1].str(),path,line,0);
    }
    if (!adapter.empty()) {
      if (row.starts_with('}')) {
        record(adapter,adapter_line,body);
        adapter.clear();
      } else if (braces)
        adapter.clear();
      else {
        body+=' ';
        body+=row;
      }
    }
    if (namespace_depth || row.starts_with("namespace "))
      namespace_depth+=braces;
    if (implementation)
      DefineCall(names,path,line,row,continued,true);
    else if (!namespace_depth)
      more_constants=HeaderConstants(path,globals,row,line,more_constants);
    std::smatch match;
    if (pending_result && std::regex_search(row,match,next_name)) {
      name=match[1].str();
      local=false;
      rank=1;
      start=line;
    } else if (!row.empty() && row.find_first_not_of(" \t\r")==0) {
      if (implementation && !namespace_depth && name.empty())
        NativeGlobals(path,globals,row,line);
      if (implementation && row.front()=='C' && std::regex_match(row,match,instance))
        AddSymbol(definitions,std::pair{original,match[1].str()},path,line,0);
      else if (std::regex_search(row,match,signature)) {
        name=match[1].str();
        local=row.find("static ")!=row.npos;
        // Prefer the guest entry point over a private helper such as ICU8.
        rank=row.find("extern \"C\"")!=row.npos;
        start=line;
      }
    }
    pending_result=row.starts_with("extern") && std::regex_match(row,result);
    if (name.empty())
      continue;
    // A translated body may take the active HolyC frame as an extra argument.
    // Leave the C++ and assembly entry points under their exact names.
    if ((!rank && (row.find("const CCmpCaller &")!=row.npos ||
                   row.find("const CStmtCaller &")!=row.npos)) ||
        (!name.ends_with("Cpp") && row.find("CExeFrame frame")!=row.npos))
      rank=2;
    if (line==start)
      parameters=0;
    const auto end=NativeSignatureEnd(row,parameters);
    if (end==row.npos)
      continue;
    if (row[end]=='{') {
      AddSymbol(names,name,path,start,0);
      if (implementation && !local)
        AddSymbol(bodies,name,path,start,0);
      if (rank==2 && name.ends_with("Linked"))
        name.resize(name.size()-6);
      else if (rank==1 && name.ends_with("Cpp")) {
        name.resize(name.size()-3);
        if (implementation) {
          const auto tail=std::string_view(row).substr(end+1);
          const auto last=tail.find_last_not_of(" \t");
          if (last==tail.npos) {
            adapter=name;
            adapter_line=start;
            body.clear();
          } else if (tail[last]=='}')
            record(name,start,tail.substr(0,last));
        }
      }
      if (implementation)
        AddSymbol(definitions,std::pair{original,name},path,start,rank);
    }
    name.clear();
  }
}

int main(int argc,char **argv)
try {
  if (argc<7)
    throw std::runtime_error("Usage: DocLinkIndex source-directory anchors symbol-index topic-index help-files inputs [installed-files...] [--projects files...]");
  const std::string root=argv[1];
  // Resolve both parsed and explicit anchors to the file that the compiler
  // opens. An explicit FI link to the source archive still opens its own copy.
  const auto projects=std::find(argv+7,argv+argc,std::string_view("--projects"));
  std::set<std::string_view> installed(argv+7,projects);
  const auto destination=[&](std::string_view file) {
    constexpr std::string_view prefix="Doc/Source/";
    if (file.starts_with(prefix) && installed.contains(file.substr(prefix.size())))
      file.remove_prefix(prefix.size());
    return file;
  };
  const std::regex named(R"(^(?:[ \t]*#define|(?:public\s+)?(?:[IU]\d+i?\s+)?(?:class|union))\s+([A-Za-z_]\w*))");
  const std::regex instance(R"(^\}\s*([A-Za-z_]\w*)\s*;)");
  const std::regex routine(R"(^(?:public\s+)?(?:(?:argpop|noargpop)\s+)?(?:(extern|import|_(?:extern|intern)\s+\w+)\s+)?(?:(?:inline|interrupt|haserrcode)\s+)*[A-Za-z_]\w*[\t *]+([A-Za-z_]\w*)\s*\()");
  const std::regex label(R"(^[ \t]*([A-Za-z_]\w*)[ \t]*::)");
  const std::regex external(R"(^(?:public\s+)?_extern\s+\w+\s*$)");
  const std::regex variable(
      R"(^(?:public\s+)?_extern\s+\w+\s+[A-Za-z_]\w*[\t *]+([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*;)");
  CNames symbols,native,names,imports,globals,variables,private_types,assembly,macros,programs;
  CGuestCalls forwarders;
  CAssemblyCalls calls;
  CNames bodies,type_aliases;
  CDocConstants constants;
  CDefinitions definitions,private_records;
  std::set<std::string> records;
  std::map<std::string,std::vector<CSourceLink>> topics;
  // The native startup code replaces these includes. Other help files
  // are registered by LexHelpFile or by their own Adam modules.
  const std::set<std::string_view> help_sources{
      "Kernel/KernelA.HH","Kernel/KernelB.HH","Kernel/KernelC.HH","Compiler/CompilerB.HH",
      "Adam/Menu.HC","Adam/Win.HC","Adam/InFile.HC","Adam/ARegistry.HC","Adam/AHash.HC"};
  std::ofstream help_out(argv[5]);
  std::ifstream inputs(argv[6]);
  std::string path;
  while (std::getline(inputs,path)) {
    if (path.ends_with(".UCPP") || path.ends_with(".UHPP")) {
      if (path.ends_with(".UHPP"))
        NativeTypes(path,constants,native,names,type_aliases);
      else {
        CNames local;
        NativeTypes(path,constants,local,private_types,type_aliases);
        const auto original=OriginalSource(path);
        for (const auto &[name,record]:local)
          if (!record.ambiguous)
            AddSymbol(private_records,std::pair{original,name},path,record.line,0);
      }
      NativeDefinitions(path,definitions,names,globals,forwarders,macros,bodies);
      continue;
    }
    if (path=="Kernel/KernelA.inc")
      KernelFrames(path,names);
    if (path.ends_with(".asm") || path=="Kernel/KernelA.inc" || path=="Kernel/KCfg.inc") {
      NativeAssembly(path,names,imports,calls,assembly,constants,macros,bodies);
      continue;
    }
    if (path.ends_with(".inc")) {
      // An include can supply either NASM or C++ macros. Its table rows
      // are fragments of the including file, not separate declarations.
      std::ifstream in(path);
      if (!in)
        throw std::runtime_error("Could not open "+path);
      std::string row;
      unsigned block=0;
      for (unsigned line=1;std::getline(in,row);line++) {
        StripComments(row,block);
        if (row.find_first_of("#%")!=row.npos)
          NativeMacro(macros,path,line,row);
      }
      continue;
    }
    const bool program=path.starts_with("Demo/") || path.starts_with("Apps/") ||
                       path.starts_with("Home/Snippets/") || path.starts_with("Home/Supplemental/");
    const auto source=RedSeaMedia::SourceName(path);
    if (!source.ends_with(".HC") && !source.ends_with(".HH"))
      continue;
    const auto file=path.starts_with(root) ? "Doc/Source/"+path.substr(root.size()) : source;
    auto bytes=FileRead(path);
    if (path!=source)
      bytes=RedSeaMedia::Expand(path,bytes);
    std::istringstream in(std::string(bytes.begin(),std::find(bytes.begin(),bytes.end(),0)));
    std::string row,pending,help_index;
    std::set<std::string> exports;
    struct CAlias { std::string label,name; unsigned line; };
    std::vector<CAlias> aliases;
    int depth=0;
    const bool help_source=path.starts_with(root) && help_sources.contains(path.substr(root.size()));
    unsigned block=0;
    bool continued=false,record=false;
    const bool header=source.ends_with(".HH");
    const bool installed_hc=!header && !destination(file).starts_with("Doc/Source/");
    for (unsigned line=1;std::getline(in,row);line++) {
      const bool newline=(row.ends_with('(') || row.ends_with("(\r")) && !in.eof();
      const bool top=depth==0;
      depth+=StripComments(row,block,true);
      if (installed_hc && !program)
        DefineCall(variables,file,line,row,continued,false);
      constexpr std::string_view directive="#help_index \"";
      constexpr std::string_view help_file="#help_file \"::/Doc/";
      if (row.starts_with(directive)) {
        const auto end=row.find('"',directive.size());
        std::string_view names(row.data()+directive.size(),
                               end==row.npos ? 0 : end-directive.size());
        if (help_source)
          help_index=names;
        while (!names.empty()) {
          const auto split=names.find(';');
          const auto name=names.substr(0,split);
          if (!name.empty())
            topics[std::string(name)].push_back({file,line,0});
          if (split==names.npos)
            break;
          names.remove_prefix(split+1);
        }
      } else if (help_source && row.starts_with(help_file)) {
        const auto end=row.find('"',help_file.size());
        const auto name=row.substr(help_file.size(),end-help_file.size());
        if (end==row.npos || name.empty() || help_index.empty() ||
            name.find_first_of("\t/\\")!=name.npos || help_index.find('\t')!=help_index.npos)
          throw std::runtime_error("Invalid help file directive in "+path);
        // Lex has read the newline when HashSrcFileSet records the position.
        help_out<<help_index<<"\t::/Doc/"<<name<<".DD.Z\t/"<<path.substr(root.size())
                <<".Z\t"<<line+1<<'\n';
      }
      std::smatch match;
      if (program) {
        DefineCall(programs,file,line,row,continued,false);
        // Asm.HC exports double-colon labels even inside an asm block.
        // The C declaration gets its own line if the same file supplies
        // the assembly body. A bare import cannot claim a program name.
        if (row.find("::")!=row.npos && std::regex_search(row,match,label)) {
          const auto label_name=exports.insert(match[1].str()).first;
          AddSymbol(programs,*label_name,file,line,0);
        } else if (top && std::regex_search(row,match,routine)) {
          if (!match[1].matched && !row.starts_with("return "))
            AddSymbol(programs,match[2].str(),file,
                      line+(newline && size_t(match.length())==row.size()),0);
          else if (match[1].matched && *match[1].first=='_') {
            const auto binding=match[1].str();
            aliases.push_back({binding.substr(binding.find_last_of(" \t")+1),match[2].str(),line});
          }
        } else if (top && std::regex_search(row,match,named))
          AddSymbol(programs,match[1].str(),file,line,0);
        continue;
      }
      // Some KernelB.HH array declarations start on the next line after
      // _extern. Link the HolyC name to the line with the declarator.
      if (header && (!pending.empty() || row.find("_extern")!=row.npos)) {
        auto text=pending.empty() ? row : pending+" "+row;
        pending.clear();
        if (std::regex_search(text,match,variable))
          AddSymbol(variables,match[1].str(),file,line,0);
        else if (std::regex_match(text,external))
          pending=std::move(text);
      }
      const bool function=std::regex_search(row,match,routine);
      const bool declaration=!function && std::regex_search(row,match,named);
      // "} gr;" declares an instance. "} GodInit;" calls the function
      // that just ended and must not hide its definition.
      const bool closing=record && row.starts_with('}');
      if (closing || function)
        record=false;
      if (declaration && row.find("#define")==row.npos) {
        record=row.find_first_of(";}")==row.npos;
        records.insert(match[1].str());
      } else if (declaration)
        constants.Define(file,line,std::string_view(row).substr(match.length()));
      if (function || declaration || std::regex_search(row,match,label) ||
          (closing && std::regex_search(row,match,instance))) {
        // Follow Kernel.PRJ, MakeAdam.HC, MakeABlkDev.HC and MakeGr.HC.
        // Keep names unique to an older file accessible through the archive.
        const bool prototype=function && match[1].matched;
        const bool alternate=file.starts_with("Doc/Source/Adam/Snd/") ||
                             file=="Doc/Source/Adam/ABlkDev/ChkDsk.HC" ||
                             file=="Doc/Source/Adam/ABlkDev/PrtDsk.HC" ||
                             file=="Doc/Source/Adam/Gr/GrMV.HC" ||
                             file=="Doc/Source/Kernel/KEnd.HC";
        const unsigned rank=alternate ? 0 :
                            prototype ? (path.ends_with(".HH") ? 2 : 1) : 3;
        // PrsFunJoin records the lexer position just after '('. LexGetChar
        // has already counted a newline there, even before the first argument.
        const unsigned location=line+(function && newline && size_t(match.length())==row.size());
        AddSymbol(symbols,match[function ? 2 : 1].str(),file,location,rank);
      }
    }
    for (const auto &alias:aliases)
      if (exports.contains(alias.label))
        AddSymbol(programs,alias.name,file,alias.line,0);
  }

  if (!inputs.eof())
    throw std::runtime_error("Could not read the source list");
  for (const auto &name:records) {
    const auto &file=symbols.at(name).file;
    if (file.ends_with(".HC") &&
        (!file.starts_with("Doc/Source/") || destination(file)!=file))
      continue;
    // The assembler and optimizer keep private state under some of the
    // same names. HolyC member offsets refer to the KernelA.HH layout.
    auto found=native.find(name+"ABI");
    if (found==native.end())
      found=native.find(name);
    if (found!=native.end() && !found->second.ambiguous && !symbols.at(name).ambiguous)
      symbols.at(name)=found->second;
  }
  for (auto &[name,link]:symbols) {
    constexpr std::string_view prefix="Doc/Source/";
    if (link.ambiguous || !link.file.starts_with(prefix))
      continue;
    if (link.file.ends_with(".HH")) {
      constants.Resolve(name,link.file,link.line);
      continue;
    }
    if (installed.contains(std::string_view(link.file).substr(prefix.size())))
      continue;
    if (records.contains(name)) {
      auto record=private_records.find({link.file,name});
      if (record!=private_records.end() && !record->second.ambiguous)
        link=record->second;
      continue;
    }
    if (constants.Resolve(name,link.file,link.line))
      continue;
    // KMathB.asm takes the random sequence constants from KernelA.inc.
    // Use only a unique file-wide definition with the same numeric value.
    if (link.file=="Doc/Source/Kernel/KMathB.HC") {
      const auto def=assembly.find(name);
      if (def!=assembly.end() && !def->second.ambiguous &&
          constants.SameValue(link.file,link.line,def->second.file,def->second.line)) {
        link=def->second;
        continue;
      }
    }
    // The guest adapter can raise a HolyC exception where the native
    // helper returns failure. Follow the exported wrapper's actual call.
    if (auto wrapper=names.find(name+"HC");wrapper!=names.end() && !wrapper->second.ambiguous) {
      auto guest=calls.guests.find({wrapper->second.file,wrapper->second.line});
      if (guest!=calls.guests.end()) {
        const auto body=names.find(guest->second);
        if (body!=names.end() && !body->second.ambiguous && body->second.file.ends_with(".UCPP") &&
            OriginalSource(body->second.file)==link.file) {
          link=body->second;
          continue;
        }
      }
    }
    auto found=definitions.find({link.file,name});
    if (found!=definitions.end() && !found->second.ambiguous)
      link=found->second;
    else if (found==definitions.end() && link.file.ends_with(".HC")) {
      // Match an exported label only in the corresponding assembly source.
      for (const auto &key:{name,name+"HC"}) {
        const auto entry=names.find(key);
        if (entry!=names.end() && !entry->second.ambiguous &&
            entry->second.file.ends_with(".asm") &&
            OriginalSource(entry->second.file)==link.file) {
          link=entry->second;
          break;
        }
      }
    }
  }
  // Only adjust the selected adapter. Exact Cpp and HC spellings still
  // open the ABI entry points, and an unrelated helper cannot win.
  for (const auto &[adapter,name]:forwarders) {
    const auto target=symbols.find(name),body=names.find(name);
    if (target==symbols.end() || target->second.ambiguous ||
        target->second.file!=adapter.first || target->second.line!=adapter.second)
      continue;
    if (body!=names.end() && !body->second.ambiguous && body->second.file==adapter.first)
      target->second=body->second;
    else {
      // PutS and DocDump overload the native name. A forwarding guest
      // adapter supplies the frame to the overload that accepts it.
      auto it=definitions.find({OriginalSource(adapter.first),name});
      if (it!=definitions.end() && it->second.rank==2 && !it->second.ambiguous &&
          it->second.file==adapter.first)
        target->second=it->second;
    }
  }
  const auto bindings=DocBindings();
  // Some native commands have no HolyC declaration on the DVD. Follow
  // the exact NameHC -> NameCpp call, leaving existing names untouched.
  for (const auto &name:bindings.commands) {
    if (symbols.contains(name) || names.contains(name))
      continue;
    auto wrapper=names.find(name+"HC");
    if (wrapper==names.end() || wrapper->second.ambiguous)
      continue;
    const auto &site=wrapper->second;
    auto call=calls.cpp.find({site.file,site.line});
    if (call==calls.cpp.end())
      continue;
    auto body=bodies.find(call->second);
    if (body!=bodies.end() && !body->second.ambiguous && body->second.file.ends_with(".UCPP"))
      symbols.emplace(name,body->second);
  }
  // Index module exports before merging in HolyC declarations. In
  // particular, LexStmt2Bin has different native and HolyC entry points.
  for (const auto &[label,definition]:bindings.modules) {
    // A native export can be an assembly adapter for a HolyC command.
    const auto &table=bodies.contains(definition) ? bodies :
                      names.contains(definition) ? names :
                      globals.contains(definition) ? globals : imports;
    auto it=table.find(definition);
    if (it==table.end() || it->second.ambiguous)
      throw std::runtime_error("No unique native definition for "+label+" ("+definition+")");
    symbols.emplace(label,it->second);
  }
  // Exact native spellings supplement the HolyC namespace. Even an
  // ambiguous HolyC name must not silently select an unrelated helper.
  symbols.merge(names);
  // A header alias is useful only when there is no definition to open.
  symbols.merge(variables);
  // A file-local type must not hide an existing link such as the disk
  // header's CExtent when the EFI loader defines its own CExtent.
  symbols.merge(private_types);
  symbols.merge(globals);
  // A cross-module import can share its spelling with the C++ body.
  // Only use the stub when the name has no definition of its own.
  symbols.merge(imports);
  // A local label may share its name with a live HolyC symbol, native
  // definition or stub. Only offer a destination for an unused name.
  symbols.merge(assembly);
  // A macro is a separate destination from each label it emits. Keep
  // existing HolyC definitions such as PUSH_C_REGS ahead of NASM names.
  symbols.merge(macros);
  LoadAnchors(argv[2],root,symbols);
  // Keep every kernel, compiler and Adam entry ahead of optional code.
  symbols.merge(programs);
  // CFifoU8 and CFifoI64 have their own HolyC declarations.
  symbols.merge(type_aliases);
  // An installed HolyC function keeps its spelling. If its C++ body
  // has that same name, offer the usual Cpp lookup for the translation.
  // Existing exports, wrapper labels and program names take precedence.
  for (const auto &[site,name]:calls.guests) {
    if (!site.first.starts_with("Adam/")) continue;
    auto source=symbols.find(name),body=bodies.find(name);
    if (source==symbols.end() || source->second.ambiguous ||
        body==bodies.end() || body->second.ambiguous ||
        !body->second.file.ends_with(".UCPP")) continue;
    const auto file=destination(source->second.file);
    if (file.starts_with("Adam/") && file.ends_with(".HC") &&
        OriginalSource(body->second.file)=="Doc/Source/"+std::string(file))
      symbols.emplace(name+"Cpp",body->second);
  }
  // Resolve native definitions first. A HolyC project copy only changes
  // where the editor opens a link that still points to the original source.
  if (projects!=argv+argc)
    installed.insert(projects+1,argv+argc);
  std::ofstream sym_out(argv[3]),topic_out(argv[4]);
  for (const auto &[name,link]:symbols)
    if (!link.ambiguous)
      sym_out<<name<<'\t'<<destination(link.file)<<','<<link.line<<'\n';
  for (const auto &[name,links]:topics)
    for (const auto &link:links)
      EmitTopic(topic_out,name,destination(link.file),link.line);
  sym_out.close();
  topic_out.close();
  help_out.close();
  if (!sym_out || !topic_out || !help_out || symbols.empty() || topics.empty())
    throw std::runtime_error("Could not write the DolDoc source indexes");
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
