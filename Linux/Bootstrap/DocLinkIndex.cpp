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
  out<<"$LK,\""<<name<<"\",A=\"FL:::/Doc/Source/"
     <<link.file<<','<<link.line<<"\"$\n";
}

int main(int argc,char **argv)
try {
  if (argc!=4)
    throw std::runtime_error("Usage: DocLinkIndex source-directory symbol-index topic-index");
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
    const auto file=path.lexically_relative(root).generic_string();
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

  std::ofstream sym_out(argv[2]),topic_out(argv[3]);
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
