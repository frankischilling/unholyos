#pragma once

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Terry A. Davis's Linux scripts read the system word list and a local
// Bible.TXT. The distribution includes a copy of each text for offline use.
inline std::string GodText(int argc,char **argv,const char *name,const char *fallback)
{
  namespace fs=std::filesystem;
  fs::path path=argc>1?argv[1]:name;
  if (argc==1 && !fs::exists(path))
    path=fs::read_symlink("/proc/self/exe").parent_path()/fallback;
  std::ifstream in(path,std::ios::binary|std::ios::ate);
  const auto size=in.tellg();
  if (size<0) throw std::runtime_error("Cannot open "+path.string());
  std::string text(size,'\0');
  in.seekg(0);
  if (!in.read(text.data(),size)) throw std::runtime_error("Cannot read "+path.string());
  return text;
}

inline std::string_view Passage(std::string_view text,unsigned line)
{
  // GodPassage uses tail -n $LINE | head -n 16. Skip the final terminator.
  if (!line) return {};
  size_t begin=text.size();
  if (text.ends_with('\n')) begin--;
  while (begin)
    if (text[--begin]=='\n' && !--line) {
      begin++;
      break;
    }
  auto end=begin;
  for (unsigned i=0;i<16;i++) {
    end=text.find('\n',end);
    if (end==text.npos) return text.substr(begin);
    end++;
  }
  return text.substr(begin,end-begin);
}

inline int GodWords(int argc,char **argv,size_t count)
{
  try {
    const auto text=GodText(argc,argv,"/usr/share/dict/words","LinuxDict.TXT");
    std::vector<std::string_view> words;
    words.reserve(std::count(text.begin(),text.end(),'\n')+1);
    std::string_view rest=text;
    while (!rest.empty()) {
      auto end=rest.find('\n');
      words.push_back(rest.substr(0,end));
      if (end==rest.npos) break;
      rest.remove_prefix(end+1);
    }
    // shuf -n samples lines without replacement, including duplicate words.
    std::random_device random("/dev/urandom");
    while (count && !words.empty()) {
      auto i=std::uniform_int_distribution<size_t>(0,words.size()-1)(random);
      std::cout<<words[i]<<' ';
      words[i]=words.back();
      words.pop_back();
      count--;
    }
    std::cout<<'\n';
    return !std::cout;
  } catch (const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
  }
}
