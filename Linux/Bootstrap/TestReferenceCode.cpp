// Cross-check Terry A. Davis's Kernel, Compiler and Adam definitions
// against the three linked objects and the source index on the DVD.
#include "ReferenceRoutines.hpp"

#include <charconv>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

using namespace ReferenceRoutines;

static std::set<std::string> TextSymbols(const fs::path &path)
{
  std::ifstream input(path);
  if (!input) throw std::runtime_error("Cannot open "+path.string());
  std::set<std::string> names;
  std::string row;
  while (std::getline(input,row)) {
    std::istringstream fields(row);
    std::string address,kind,symbol;
    if (!(fields>>address>>kind>>symbol) || (kind!="t" && kind!="T" && kind!="W"))
      continue;
    // Drop the demangled parameter list. A NASM local such as
    // GrUpdateTextFGRow.cell does not establish a GrUpdateTextFGRow entry.
    names.insert(symbol.substr(0,symbol.find('(')));
  }
  return names;
}

struct CSource
{
  std::string path;
  size_t line;
};

// Match a complete identifier. DocD and DocDm, for example, share a
// file and the shorter spelling also occurs in the longer name.
static bool Spelling(std::string_view row,std::string_view name)
{
  if (name.empty()) return false;
  size_t pos=0;
  while ((pos=row.find(name,pos))!=row.npos) {
    auto start=pos;
    pos+=name.size();
    if (start && NameChar(row[start-1])) continue;
    auto end=pos;
    while (end<row.size() && NameChar(row[end])) end++;
    auto suffix=row.substr(pos,end-pos);
    if (suffix.empty() || suffix=="Cpp" || suffix=="HC" || suffix=="GuestCpp" ||
        suffix=="GuestHC" || suffix=="Linked" || suffix=="Guest" ||
        suffix=="Text" || suffix=="Run" || suffix=="Cnt" || suffix=="Checked" ||
        suffix=="OrThrowCpp" || suffix=="OrThrowFromHolyC" || suffix=="FromHolyC")
      return true;
  }
  return false;
}

class CLinks
{
  std::map<std::string,CSource> symbols;
  std::map<std::string,std::vector<std::string>> sources;

public:
  explicit CLinks(const fs::path &path)
  {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open "+path.string());
    std::string name,target;
    while (input>>name>>target) {
      const auto split=target.rfind(',');
      size_t line=0;
      const auto end=target.data()+target.size();
      if (split==target.npos) throw std::runtime_error("Missing source line for "+name);
      const auto [p,err]=std::from_chars(target.data()+split+1,end,line);
      if (err!=std::errc{} || p!=end || !line ||
          !symbols.emplace(name,CSource{target.substr(0,split),line}).second)
        throw std::runtime_error("Invalid source link "+name+" "+target);
    }
  }

  CSource Check(const std::string &key,const std::string &name,const std::string &alias={})
  {
    auto found=symbols.find(key);
    if (found==symbols.end()) throw std::runtime_error("Missing source link "+key);
    auto &src=found->second;
    auto &lines=sources[src.path];
    if (lines.empty()) {
      // The public headers are installed from the reference archive.
      fs::path path=src.path;
      if (path.extension()==".HH") path="Linux/Fixtures/DocLinkSources"/path;
      std::ifstream file(path);
      std::string row;
      while (std::getline(file,row)) {
        if (row.ends_with('\r')) row.pop_back();
        lines.push_back(row);
      }
    }
    auto matches=[&](const std::string &row) {
      return Spelling(row,name) || Spelling(row,alias);
    };
    // PrsFunJoin records the lexer position just after the opening
    // parenthesis. MassOrSpringFind starts its arguments on the next line.
    if (src.line<=lines.size() &&
        (matches(lines[src.line-1]) ||
         (src.line>1 && lines[src.line-2].ends_with('(') && matches(lines[src.line-2]))))
      return src;
    throw std::runtime_error("Wrong source line for "+key+" in "+src.path+","+
                             std::to_string(src.line));
  }
};

static std::string NativeName(const CRoutine &f)
{
  if (f.name=="throw") return "ThrowCpp";
  if (f.name=="WinMgrTask") return "WinMgrTaskEntry";
  if (f.name=="MakeAll")
    return f.path=="Adam/Opt/Boot/BootDVDIns.HC" ? "MakeAllDVDHC" : "MakeAllHDHC";
  if (f.name=="DrawIt")
    return f.path=="Adam/Gr/SpriteMesh.HC" ? "MeshDrawItCpp" : "DitherColorDrawItCpp";
  return f.name;
}

static bool Function(const CRoutine &f,CLinks &links,const std::set<std::string> &text,
                     const std::set<std::string> &sound)
{
  const auto name=NativeName(f);
  const auto key=f.name=="DrawIt" || f.name=="MakeAll" ? name : f.name;
  const auto src=links.Check(key,name);
  auto origin=f.path.substr(0,f.path.size()-3);
  if (f.path.starts_with("Adam/Snd/") && sound.contains(name)) origin="Adam/ASnd";
  if (f.name=="DocD" || f.name=="DocDm") origin="Adam/DolDoc/DocHex";
  if (f.name=="StrPrint") origin="Kernel/KUtils";
  if (!src.path.starts_with(origin))
    throw std::runtime_error("Wrong source for "+key+" in "+src.path);

  if (text.contains(name)) return true;
  if (name==f.name && (text.contains(name+"Cpp") || text.contains(name+"HC") ||
                       text.contains(name+"GuestHC"))) return true;
  // GCC and Clang inline these three file-local routines. Require their
  // source definitions and the linked entry that calls them.
  if (f.path=="Adam/AutoComplete/ACDictGen.HC" &&
      (name=="ACDPreprocess" || name=="ACDSortWords" || name=="ACDGen") &&
      text.contains("ACDictGenCpp")) {
    links.Check(key,"static bool "+name);
    return false;
  }
  throw std::runtime_error("No linked code for "+name);
}

static void Assembly(const CRoutine &f,CLinks &links,const std::set<std::string> &text)
{
  links.Check(f.label,f.label);
  links.Check(f.name,f.name,f.label);
  if (text.contains(f.label)) return;
  // The installed GrAsm and GrTextBase files bind these original labels
  // in Adam. Native screen code calls the corresponding SysV entries.
  static const std::map<std::string,std::string> entries{
    {"_GR_UPDATE_LINE64","GrUpdateLine64"},
    {"_GR_UPDATE_LINE64_FLUSH_CACHE","GrUpdateLine64FlushCache"},
    {"_DC_BLOT_COLOR4","DCBlotColor4"},
    {"_IS_PIX_COVERED0","IsPixCovered0Cpp"},
    {"_TEXT_CHAR","TextCharCpp"},
    {"_TEXT_LEN_STR","TextLenStrCpp"},
    {"_TEXT_LEN_ATTR_STR","TextLenAttrStrCpp"},
    {"_TEXT_LEN_ATTR","TextLenAttrCpp"},
  };
  auto entry=entries.find(f.label);
  if (entry==entries.end() || !text.contains(entry->second))
    throw std::runtime_error("No linked code for "+f.label);
}

int main(int argc,char **argv)
try {
  if (argc!=4 || !*argv[1])
    throw std::runtime_error("Usage: TestReferenceCode TEMPLEOS_REFERENCE_DIR Symbols.TXT ReferenceCode.nm");
  CLinks links(argv[2]);
  const auto text=TextSymbols(argv[3]);
  const auto project=Routines(argv[1]);
  std::set<std::string> paths,names,labels,sound;
  for (const auto &f:project.functions)
    if (f.path=="Adam/ASnd.HC") sound.insert(f.name);
  size_t inlined=0;
  for (const auto &f:project.functions) {
    paths.insert(f.path);
    names.insert(f.name);
    if (!Function(f,links,text,sound)) inlined++;
  }
  for (const auto &f:project.assembly) {
    labels.insert(f.label);
    Assembly(f,links,text);
  }
  std::cout<<project.functions.size()<<" HolyC bodies in "<<paths.size()<<" files, "
           <<names.size()<<" names, "<<inlined<<" inline helpers\n"
           <<project.assembly.size()<<" assembly declarations, "<<labels.size()<<" labels\n";
  if (project.functions.size()!=1843 || paths.size()!=196 || names.size()!=1819 ||
      project.assembly.size()!=130 || labels.size()!=106)
    throw std::runtime_error("Unexpected routine counts for the pinned TempleOS projects");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
