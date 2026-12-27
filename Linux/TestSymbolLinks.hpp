#pragma once

// EdLinkCvt selects one visible source for a name, even when the name
// refers to both a function and an assembly export.
static std::set<std::string> ManualNames(const Rows &rows)
{
  std::set<std::string> names;
  for (const auto &[key,value]:rows) {
    std::string_view rest(key);
    const auto type=Word(rest);
    std::string_view fields(value);
    if (type=="FUN" || type=="GLB" || type=="DEF" || type=="EXP" || type=="HLP" ||
        (type=="CLS" && (Hex(Word(fields))&HTT_CLASS)))
      names.emplace(rest);
  }
  return names;
}

static std::string SourceText(const RedSeaMedia::CFiles &dvd,const std::string &path)
{
  const auto *file=&path;
  std::string alternate;
  if (!dvd.contains(path)) {
    alternate=path.ends_with(".Z") ? RedSeaMedia::SourceName(path) : path+".Z";
    file=&alternate;
  }
  auto it=dvd.find(*file);
  if (it==dvd.end())
    throw std::runtime_error("Missing file for manual link to "+path);
  const auto text=RedSeaMedia::Expand(*file,it->second);
  return {text.begin(),std::find(text.begin(),text.end(),0)};
}

// A compressed file and its plain name address the same document.
// Original Home files are installed at the root of the source archive.
static std::string_view OriginalPath(std::string_view path)
{
  if (path.starts_with("Doc/Source/Home") && path.find('/',11)==path.npos)
    path.remove_prefix(11);
  if (path.starts_with("Home/Home"))
    path.remove_prefix(5);
  if (path.ends_with(".Z"))
    path.remove_suffix(2);
  return path;
}

static bool AtDefinition(std::string_view index,const std::string &name,
                         std::string_view path,std::string_view line)
{
  auto *target=DocSymbolFind(index.data(),index.size(),name.c_str());
  if (!target)
    return false;
  auto row=index.substr(target-index.data());
  row=row.substr(0,row.find('\n'));
  const auto comma=row.rfind(',');
  if (comma==row.npos || row.substr(comma+1)!=line)
    return false;
  auto file=row.substr(0,comma);
  return file==path || (!name.starts_with("__unholyos_") &&
                        OriginalPath(file)==OriginalPath(path));
}

static bool AtDeclaration(const std::vector<std::string> &lines,size_t n,const std::string &name)
{
  if (!n || n>lines.size() || name.empty())
    return false;
  auto id=[](unsigned char c) { return std::isalnum(c) || c=='_'; };
  const auto &s=lines[n-1];
  for (size_t i=0;(i=s.find(name,i))!=s.npos;i+=name.size())
    if ((!i || !id(s[i-1])) && (i+name.size()==s.size() || !id(s[i+name.size()])))
      return true;
  // The lexer can count a newline after '(' or an exported label's '::'
  // before the compiler records the declaration.
  if (n==1)
    return false;
  const auto &prev=lines[n-2];
  if (prev.ends_with(name+"(")) {
    auto start=prev.size()-name.size()-1;
    return !start || !id(prev[start-1]);
  }
  return prev==name+"::";
}

struct CTable
{
  Rows rows,manual;
};

static void CheckManual(const CTable &table,const fs::path &iso,const Rows &original={})
{
  const auto &[rows,manual]=table;
  const auto names=ManualNames(rows);
  Check(names.size()==manual.size(),"Unexpected number of manual links");
  const bool stock=iso.empty();
  RedSeaMedia::CFiles dvd;
  std::string index;
  std::map<std::string,std::vector<std::string>> files;
  std::set<std::string> misses;
  size_t modules=0,indexed=0,matched=0;
  if (!stock) {
    dvd=RedSeaMedia::ReadRedSea(FileRead(iso),RedSeaMedia::CTree::Distribution);
    index=SourceText(dvd,"Doc/Source/Symbols.TXT");
  }
  for (const auto &name:names) {
    auto it=manual.find(name);
    if (it==manual.end())
      throw std::runtime_error("Missing manual link for "+name);
    std::string_view path(it->second);
    const auto kind=Word(path);
    const auto line=Word(path);
    if (stock && kind=="-1" && line=="1" && path=="-") {
      misses.insert(name);
      continue;
    }
    if (kind!="3" || !path.starts_with("T:/") || path.size()==3)
      throw std::runtime_error("Invalid manual link for "+name+": "+it->second);
    path.remove_prefix(3);
    if (path.starts_with("Doc/Source/Kernel/") || path.starts_with("Doc/Source/Compiler/") ||
        path.starts_with("Doc/Source/Adam/"))
      throw std::runtime_error("Manual link used an archive instead of the project: "+name);
    size_t n;
    auto [end,error]=std::from_chars(line.data(),line.data()+line.size(),n);
    if (error!=std::errc{} || end!=line.data()+line.size() || !n)
      throw std::runtime_error("Invalid manual line for "+name);
    if (stock)
      continue;
    auto [src,added]=files.try_emplace(std::string(path));
    auto &lines=src->second;
    if (added) {
      std::istringstream input(SourceText(dvd,src->first));
      for (std::string row;std::getline(input,row);)
        lines.emplace_back(std::move(row));
    }
    if (n>lines.size())
      throw std::runtime_error("Manual line outside file for "+name);
    if (AtDefinition(index,name,path,line)) {
      ++indexed;
      modules+=name.starts_with("__unholyos_");
      continue;
    }
    auto file=OriginalPath(path);
    if (name.starts_with("__unholyos_") ||
        (!file.ends_with(".HC") && !file.ends_with(".HH") && !file.ends_with(".PRJ")))
      throw std::runtime_error("Manual link missed definition for "+name+": "+it->second);
    if (auto expected=original.find(name);expected!=original.end()) {
      std::string_view old(expected->second);
      if (Word(old)!="3" || Word(old)!=line || !old.starts_with("T:/") ||
          OriginalPath(old.substr(3))!=OriginalPath(path))
        throw std::runtime_error("Different HolyC declaration for "+name+": "+it->second);
      ++matched;
    }
    // Help names are document paths, registered at the first statement
    // after #help_file. Compare those links with the live help record.
    if (auto help=rows.find("HLP "+name);help!=rows.end()) {
      auto link=std::string_view(help->second);
      const auto pos=link.rfind(" FL:");
      if (pos==link.npos || link.substr(pos+7)!=src->first+","+std::string(line))
        throw std::runtime_error("Different help declaration for "+name);
    } else if (!AtDeclaration(lines,n,name))
      throw std::runtime_error("Missing HolyC declaration for "+name+": "+it->second);
  }
  if (stock) {
    Check(misses==std::set<std::string>{"ST_HOST_OSES","ST_HOST_VMS","ST_RAINBOW_10",
                                         "ST_RHYTHM_COMPLEXITY"},"Unexpected stock link failures");
    std::cout<<"Checked "<<names.size()<<" TempleOS manual links, including four misses\n";
  } else {
    Check(modules>=579,"Missing native module links");
    std::cout<<"Checked "<<names.size()<<" manual links in "<<files.size()
             <<" installed files, including "<<indexed<<" indexed lines and "<<modules
             <<" module definitions\n";
    if (!original.empty())
      std::cout<<"Matched "<<matched<<" additional HolyC locations with TempleOS\n";
  }
}
