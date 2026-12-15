#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace fs=std::filesystem;

struct CSourceLink
{
  std::string file;
  unsigned line;
  unsigned rank;
  bool ambiguous=false;
};

static void EmitTopic(std::ostream &out,std::string_view name,
                      const CSourceLink &link)
{
  if (name.find_first_of("$\"\\\r\n")!=name.npos)
    throw std::runtime_error("Invalid link index name in "+link.file);
  out<<"$LK,\""<<name<<"\",A=\"FL:::/"
     <<link.file<<','<<link.line<<"\"$\n";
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

int main(int argc,char **argv)
try {
  if (argc!=5)
    throw std::runtime_error("Usage: DocLinkIndex source-directory anchors symbol-index topic-index");
  const fs::path root=argv[1];
  const std::regex named(R"(^(?:#define|(?:public[ \t]+)?(?:class|union))[ \t]+([A-Za-z_]\w*))");
  const std::regex routine(R"(^(?:(?:public|extern|inline|interrupt|_extern[ \t]+\w+)[ \t]+)*[A-Za-z_]\w*[ \t*]+([A-Za-z_]\w*)[ \t]*\()");
  const std::regex label(R"(^([A-Za-z_]\w*)::)");
  std::map<std::string,CSourceLink> symbols;
  std::map<std::string,std::vector<CSourceLink>> topics;
  std::set<fs::path> files;
  for (const auto &file:fs::recursive_directory_iterator(root))
    if (file.is_regular_file() && (file.path().extension()==".HC" ||
                                  file.path().extension()==".HH"))
      files.insert(file.path());

  for (const auto &path:files) {
    const auto file="Doc/Source/"+path.lexically_relative(root).generic_string();
    std::ifstream in(path,std::ios::binary);
    if (!in)
      throw std::runtime_error("Could not open "+path.string());
    std::string row;
    for (unsigned line=1;std::getline(in,row);line++) {
      const auto nul=row.find('\0');
      if (nul!=row.npos)
        row.resize(nul);
      constexpr std::string_view directive="#help_index \"";
      if (row.starts_with(directive)) {
        const auto end=row.find('"',directive.size());
        std::string_view names(row.data()+directive.size(),
                               end==row.npos ? 0 : end-directive.size());
        while (!names.empty()) {
          const auto split=names.find(';');
          const auto name=names.substr(0,split);
          if (!name.empty())
            topics[std::string(name)].push_back({file,line,0});
          if (split==names.npos)
            break;
          names.remove_prefix(split+1);
        }
      }
      std::smatch match;
      if (std::regex_search(row,match,named) || std::regex_search(row,match,label) ||
          std::regex_search(row,match,routine)) {
        const unsigned rank=path.extension()==".HH" || row.starts_with("extern") ||
                            row.starts_with("_extern") ? 1 : 2;
        auto [symbol,added]=symbols.try_emplace(match[1].str(),CSourceLink{file,line,rank});
        if (!added && symbol->second.rank<rank)
          symbol->second={file,line,rank};
        else if (!added && symbol->second.rank==rank)
          symbol->second.ambiguous=true;
      }
      if (nul!=row.npos)
        break;
    }
  }

  LoadAnchors(argv[2],root,symbols);
  std::ofstream sym_out(argv[3]),topic_out(argv[4]);
  for (const auto &[name,link]:symbols)
    if (!link.ambiguous)
      sym_out<<name<<'\t'<<link.file<<','<<link.line<<'\n';
  for (const auto &[name,links]:topics)
    for (const auto &link:links)
      EmitTopic(topic_out,name,link);
  sym_out.close();
  topic_out.close();
  if (!sym_out || !topic_out || symbols.empty() || topics.empty())
    throw std::runtime_error("Could not write the DolDoc source indexes");
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
