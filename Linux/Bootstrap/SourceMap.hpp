#pragma once

#include "../../Kernel/KernelA.UHPP"
#include "../../Kernel/NativeSourceMap.UHPP"
#include "../../Kernel/SerialDev/Keyboard.UHPP"
#include "../../Adam/DolDoc/DocLinkIndex.UHPP"
#include "../BootMedia.hpp"
#include "AssemblyEntry.hpp"
#include "NativeBodyName.hpp"
#include "RandomEntry.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <spawn.h>
#include <string>
#include <sys/wait.h>
#include <system_error>

extern char **environ;

static_assert(offsetof(CDocBin, data) - offsetof(CDocBin, num) == 16);

struct CSourceMapExport
{
  std::string name;
  uint64_t start, limit, offset;
};

struct CSourceMapLine
{
  std::string file;
  uint32_t line;
};

// Terry A. Davis's kernel and compiler maps list the original definitions.
// Only function records have binary attachments. The addresses in those
// attachments belong to the original images and never enter our map.
using CHolyCDefinitions=std::map<std::string,CSourceMapLine>;

static void ReadDefinitions(CHolyCDefinitions &result,const char *file_name,
                            std::string_view directory)
{
  std::ifstream input(file_name,std::ios::binary);
  std::string text;
  if (!std::getline(input,text,'\0') || input.eof())
    throw std::runtime_error(std::string("Cannot read ")+file_name);
  constexpr std::string_view prefix="$LK,\"",file="\",A=\"FL:::/",binary="\",BI=";
  for (std::string_view rest=text;!rest.empty();) {
    const auto end=rest.find('\n');
    const auto row=rest.substr(0,end);
    rest.remove_prefix(end==rest.npos?rest.size():end+1);
    const auto bin=row.find(binary);
    if (bin==row.npos)
      continue;
    const auto split=row.find(file),comma=row.rfind(',',bin);
    if (!row.starts_with(prefix) || split==row.npos || split<=prefix.size() ||
        comma==row.npos || comma<=split+file.size() || comma>=bin)
      throw std::runtime_error("Invalid function in a reference map");
    const auto name=row.substr(prefix.size(),split-prefix.size());
    const auto path=row.substr(split+file.size(),comma-split-file.size());
    uint32_t line=0;
    const auto number=std::from_chars(row.data()+comma+1,row.data()+bin,line);
    if (!path.starts_with(directory) || !path.ends_with(".HC.Z") ||
        number.ec!=std::errc{} || number.ptr!=row.data()+bin || !line ||
        !result.emplace(name,CSourceMapLine{std::string(path),line}).second)
      throw std::runtime_error("Invalid HolyC source link for "+std::string(name));
  }
}

// HashEntrySize moved into the kernel and three DVD functions into the
// compiler module. Match their guest names in either export table.
static CHolyCDefinitions HolyCDefinitions()
{
  CHolyCDefinitions result;
  ReadDefinitions(result,"Linux/Fixtures/ReferenceMaps/Kernel.MAP","Kernel/");
  ReadDefinitions(result,"Linux/Fixtures/ReferenceMaps/Compiler.MAP","Compiler/");
  if (result.size()!=868)
    throw std::runtime_error("Incomplete HolyC function maps");
  return result;
}

struct CAssemblySite
{
  CSourceMapLine location;
  bool label;
  bool imported;
};

// HC_DEFINE_LISTS leaves a local label at each return address. Keep
// the order from the C++ table, including rows split across lines.
constexpr std::string_view list_site_prefix="..@define_";

static std::map<std::string,CAssemblySite,std::less<>> SourceMapWrappers()
{
  std::map<std::string,CAssemblySite,std::less<>> wrappers;
  const auto read=[&](const std::filesystem::path &path) {
    if (path.extension()==".UCPP") {
      constexpr std::string_view prefix="extern \"C\" const CDefineListInit ";
      std::ifstream in(path);
      std::string row,table;
      unsigned idx=0;
      for (uint32_t line=1;std::getline(in,row);line++) {
        const auto begin=row.find_first_not_of(" \t\r");
        if (begin==row.npos)
          continue;
        const std::string_view text(row.data()+begin,row.find_last_not_of(" \t\r")-begin+1);
        if (text.starts_with(prefix)) {
          const auto end=text.find('[',prefix.size());
          if (end==text.npos || !text.substr(end).starts_with("[]"))
            continue;
          table=text.substr(prefix.size(),text.find_last_not_of(" \t",end-1)+1-prefix.size());
          idx=0;
        } else if (!table.empty() && text.starts_with("CDefineListInit{")) {
          auto name=std::string(list_site_prefix)+table+"_"+std::to_string(idx++);
          if (!wrappers.try_emplace(name,CAssemblySite{{path.generic_string(),line},true,false}).second)
            throw std::runtime_error("Duplicate list initializer "+name);
        } else if (text.starts_with("};"))
          table.clear();
      }
      return;
    }
    if (path.extension()!=".asm")
      return;
    std::ifstream in(path);
    std::string row;
    for (uint32_t line=1;std::getline(in,row);line++) {
      auto add=[&](std::string name,bool label,bool imported=false) {
        auto [entry,inserted]=wrappers.try_emplace(std::move(name),
                              CAssemblySite{{path.generic_string(),line},label,imported});
        if (!inserted)
          entry->second={};
      };
      if (const auto random=RandomEntry(row);!random.empty()) {
        add(std::string(random)+"HC",false);
        add(std::string(random)+"Cpp",false);
        continue;
      }
      const auto start=row.find_first_not_of(" \t");
      if (start==row.npos)
        continue;
      const std::string_view text(row.data()+start,row.size()-start);
      const auto space=text.find_first_of(" \t;\r");
      const auto token=text.substr(0,space);
      const bool label=token.ends_with(':');
      if (label) {
        if (token.starts_with('.') || token.starts_with('%'))
          continue;
        add(std::string(token.substr(0,token.size()-1)),true);
      } else {
        const auto entry=AssemblyEntry(text);
        if (!entry.name.empty())
          add(std::string(entry.name),false,entry.imported);
      }
    }
  };
  for (const auto *dir:{"Kernel","Adam","Compiler"})
    for (const auto &file:std::filesystem::recursive_directory_iterator(dir))
      if (file.is_regular_file())
        read(file.path());
  for (const auto &file:std::filesystem::directory_iterator("."))
    if (file.is_regular_file())
      read(file.path().lexically_normal());
  return wrappers;
}

static std::string SourceMapPath(std::string_view path)
{
  const auto root = std::filesystem::current_path();
  auto name = std::filesystem::path(path).lexically_normal();
  if (name.is_absolute())
    name = name.lexically_relative(root);
  if (name.empty() || *name.begin() == "..")
    return {};
  // Test kernels include boot probes from the host tree. Their source
  // files are absent from the mounted kernel and compiler directories.
  if (*name.begin()=="Linux")
    return {};
  const auto ext = name.extension();
  if (ext != ".UCPP" && ext != ".UHPP" && ext != ".cpp" && ext != ".hpp" &&
      ext != ".asm" && ext != ".inc")
    return {};
  if (std::filesystem::is_regular_file(root / name))
    return name.generic_string();
  if (ext == ".asm" || ext == ".inc") {
    // NASM can prefix the project-relative source or include name
    // with the directory containing the assembly file.
    for (auto first = std::next(name.begin()); first != name.end(); ++first) {
      std::filesystem::path suffix;
      for (auto part = first; part != name.end(); ++part)
        suffix /= *part;
      if (std::filesystem::is_regular_file(root / suffix))
        return suffix.generic_string();
    }
  }
  return {};
}

static std::map<uint64_t, CSourceMapLine>
SourceMapLines(const std::filesystem::path &image, const std::string &section,
               const char *addr2line, std::span<const CSourceMapExport> exports,
               std::span<const CSourceMapExport> bodies)
{
  auto close = [](FILE *file) { std::fclose(file); };
  using CFile = std::unique_ptr<FILE, decltype(close)>;
  CFile input(std::tmpfile(), close), output(std::tmpfile(), close);
  if (!input || !output)
    throw std::system_error(errno, std::generic_category(),
                            "Source map stream");

  std::vector<std::pair<uint64_t, uint64_t>> ranges;
  for (auto list:{exports,bodies})
    for (const auto &entry:list)
      ranges.emplace_back(entry.start,entry.limit);
  std::sort(ranges.begin(), ranges.end());
  uint64_t next = 0, requested = 0;
  for (const auto &[start, limit] : ranges) {
    for (auto addr = std::max(next, start); addr < limit; ++addr) {
      if (std::fprintf(input.get(), "0x%llx\n",
                       static_cast<unsigned long long>(addr)) < 0)
        throw std::runtime_error("Could not write addresses for addr2line");
      ++requested;
    }
    next = std::max(next, limit);
  }
  if (std::fflush(input.get()) || std::fseek(input.get(), 0, SEEK_SET))
    throw std::runtime_error("Could not rewind source map addresses");

  posix_spawn_file_actions_t actions;
  int error = posix_spawn_file_actions_init(&actions);
  if (error)
    throw std::system_error(error, std::generic_category(), "addr2line setup");
  error = posix_spawn_file_actions_adddup2(&actions, fileno(input.get()), 0);
  if (!error)
    error = posix_spawn_file_actions_adddup2(&actions, fileno(output.get()), 1);
  auto elf = image.string();
  std::array<const char *, 8> args{
      addr2line, "-a", "-i", "-e", elf.c_str(), "-j", section.c_str(), nullptr};
  pid_t pid = 0;
  if (!error)
    error = posix_spawnp(&pid, addr2line, &actions, nullptr,
                         const_cast<char *const *>(args.data()), environ);
  posix_spawn_file_actions_destroy(&actions);
  if (error)
    throw std::system_error(error, std::generic_category(), addr2line);
  int status = 0;
  pid_t waited;
  do {
    waited = waitpid(pid, &status, 0);
  } while (waited < 0 && errno == EINTR);
  if (waited != pid || !WIFEXITED(status) || WEXITSTATUS(status) ||
      std::fseek(output.get(), 0, SEEK_SET))
    throw std::runtime_error("addr2line failed for " + elf + " " + section);

  std::map<uint64_t, CSourceMapLine> lines;
  std::map<std::string, std::string, std::less<>> paths;
  std::array<char, 8192> buffer{};
  uint64_t addr = 0, received = 0;
  while (std::fgets(buffer.data(), buffer.size(), output.get())) {
    std::string_view row(buffer.data());
    if (!row.ends_with('\n'))
      throw std::runtime_error("Incomplete addr2line output");
    row.remove_suffix(1);
    if (row.starts_with("0x")) {
      uint64_t value;
      const auto parsed =
          std::from_chars(row.data() + 2, row.data() + row.size(), value, 16);
      if (parsed.ec == std::errc{} && parsed.ptr == row.data() + row.size()) {
        if (received && value <= addr)
          throw std::runtime_error("addr2line returned unordered addresses");
        addr = value;
        ++received;
        continue;
      }
    }
    const auto colon = row.rfind(':');
    if (!received || colon == row.npos)
      throw std::runtime_error("Unexpected addr2line output");
    uint32_t line;
    const auto parsed =
        std::from_chars(row.data() + colon + 1, row.data() + row.size(), line);
    if (parsed.ec != std::errc{} || !line)
      continue;
    const auto raw = row.substr(0, colon);
    auto [file, added] = paths.try_emplace(std::string(raw));
    if (added)
      file->second = SourceMapPath(raw);
    // With -i the enclosing function follows its inlined callees.
    if (!file->second.empty())
      lines.insert_or_assign(addr, CSourceMapLine{file->second, line});
  }
  if (std::ferror(output.get()) || received != requested)
    throw std::runtime_error("addr2line output did not cover every address");
  return lines;
}


class CSourceMap
{
public:
  explicit CSourceMap(const char *index)
  {
    if (index)
      symbols=FileRead(index);
  }

  // MapFileLoad accepts a plain link for an export without instructions.
  // Use the same definition as MN: and leave the binary ids for functions.
  void AddLink(const std::string &name,const char *definition=nullptr)
  {
    if (symbols.empty())
      return;
    // KbdTableLinks installs the original scan tables before Adam starts.
    for (const auto &table:kbd_table_links)
      if (name==table.name)
        return;
    const auto *base=reinterpret_cast<const char *>(symbols.data());
    const auto *link=DocSymbolFind(base,symbols.size(),name.c_str());
    if (!link && definition)
      link=DocSymbolFind(base,symbols.size(),definition);
    if (!link)
      return;
    const auto *end=base+symbols.size();
    const auto *nl=std::find(link,end,'\n');
    const std::string_view location(link,nl-link);
    const auto comma=location.find(',');
    if (nl==end || !comma || comma==location.npos ||
        name.find_first_of("$\"\\\r\n")!=name.npos ||
        location.find_first_of("$\"\\\r\t")!=location.npos)
      throw std::runtime_error("Invalid symbol link for "+name);
    uint32_t line;
    const auto parsed=std::from_chars(link+comma+1,nl,line);
    if (parsed.ec!=std::errc{} || parsed.ptr!=nl || !line)
      throw std::runtime_error("Invalid symbol line for "+name);
    labels+="$LK,\""+name+"\",A=\"FL:::/"+std::string(location)+"\"$\n";
  }

  void Add(const CSourceMapExport &entry,
           const std::map<uint64_t, CSourceMapLine> &lines,
           const CSourceMapLine *wrapper,const CSourceMapLine *definition)
  {
    const auto first = lines.lower_bound(entry.start);
    if (!wrapper && (first == lines.end() || first->first >= entry.limit))
      return AddLink(entry.name);
    // Named links and the classic line table describe the HolyC definition.
    // The native table still maps native instruction offsets to the compiled files.
    const auto &location=definition?*definition:wrapper?*wrapper:first->second;
    const auto &file=location.file;
    std::map<uint32_t, uint32_t> body;
    if (definition || wrapper)
      body.emplace(location.line,entry.offset);
    else
      for (auto row=first;row!=lines.end() && row->first<entry.limit;++row)
        if (row->second.file==file)
          body.try_emplace(row->second.line,entry.offset+row->first-entry.start);
    const uint32_t min = body.begin()->first, max = body.rbegin()->first;
    const uint64_t classic_size =
        offsetof(CDbgInfo, body) + (uint64_t{max} - min + 2) * sizeof(uint32_t);
    if (classic_size > UINT32_MAX ||
        entry.offset + entry.limit - entry.start > UINT32_MAX ||
        entry.name.find_first_of("$\"\\\r\n") != entry.name.npos ||
        file.find_first_of("$\"\\,\r\n") != file.npos)
      throw std::runtime_error("Invalid source map extent or name for " +
                               entry.name);
    if (wrapper) {
      // Adjacent adapters share a boundary. A real start takes priority
      // over the zero-line marker left by the preceding range.
      adapters.insert_or_assign(entry.offset,*wrapper);
      adapters.try_emplace(entry.offset+entry.limit-entry.start,CSourceMapLine{});
    }
    auto rows=Rows(entry,lines,first,wrapper);
    if (classic_size+rows.size()>UINT32_MAX)
      throw std::runtime_error("Oversized native source map for "+entry.name);
    ++count;
    text += "$LK,\"" + entry.name + "\",A=\"FL:::/" + file + "," +
            std::to_string(location.line) +
            "\",BI=" + std::to_string(count) + "$\n";
    U32(count);
    U32(0);
    const bool indexed=entry.name==NATIVE_KERNEL_MAP || entry.name==NATIVE_COMPILER_MAP;
    if (indexed) {
      bin_size=bins.size();
      anchor=entry.offset;
    }
    U32(classic_size+rows.size());
    U32(1);
    U32(min);
    U32(max);
    body.begin()->second = entry.offset;
    for (uint64_t line = min; line <= max; ++line) {
      const auto address = body.find(line);
      U32(address != body.end() ? address->second : 0);
    }
    U32(entry.offset + entry.limit - entry.start);
    if (indexed)
      anchor_rows=bins.size();
    bins.insert(bins.end(),rows.begin(),rows.end());
    if (indexed)
      anchor_end=bins.size();
  }

  void AddBody(const CSourceMapExport &entry,
               const std::map<uint64_t,CSourceMapLine> &lines,
               const CSourceMapLine *wrapper)
  {
    const auto first=lines.lower_bound(entry.start);
    if (!wrapper && (first==lines.end() || first->first>=entry.limit))
      return;
    const auto name=NativeBodyName(entry.name);
    if (name.empty())
      return;
    const auto limit=entry.offset+entry.limit-entry.start;
    if (limit>UINT32_MAX || entry.offset>=limit || data.size()>UINT32_MAX)
      throw std::runtime_error("Invalid native function range for "+name);
    bodies.push_back({uint32_t(entry.offset),uint32_t(limit),uint32_t(data.size())});
    auto rows=Rows(entry,lines,first,wrapper);
    data.insert(data.end(),rows.begin(),rows.end());
    data.insert(data.end(),name.begin(),name.end());
    data.push_back(0);
    while (data.size()%4)
      data.push_back(0);
  }

  Bytes Save()
  {
    if (!count)
      throw std::runtime_error("No exported source lines found");
    if (anchor_rows && !bodies.empty())
      FinishBodies();
    text+=labels;
    Bytes bytes(text.begin(), text.end());
    bytes.push_back(0);
    bytes.insert(bytes.end(), bins.begin(), bins.end());
    return bytes;
  }

private:
  std::string text,labels;
  Bytes symbols;
  Bytes bins;
  uint32_t count = 0;
  size_t bin_size=0,anchor_rows=0,anchor_end=0;
  uint32_t anchor=0;
  Bytes data;
  std::vector<CNativeSourceBody> bodies;
  std::map<uint64_t,CSourceMapLine> adapters;

  void FinishBodies()
  {
    if (!adapters.empty()) {
      Bytes prefix;
      AppendU32(prefix,NATIVE_SOURCE_ADAPTERS);
      const auto rows=PackRows("assembly adapters",0,[&](const auto &add) {
        for (const auto &[offset,source]:adapters)
          add(offset,source.line?&source:nullptr);
      });
      prefix.insert(prefix.end(),rows.begin(),rows.end());
      while (prefix.size()%4)
        prefix.push_back(0);
      if (prefix.size()+data.size()>UINT32_MAX)
        throw std::runtime_error("Oversized adapter directory");
      data.insert(data.begin(),prefix.begin(),prefix.end());
      for (auto &body:bodies)
        body.rows+=prefix.size();
    }
    std::sort(bodies.begin(),bodies.end(),[](const auto &a,const auto &b) {
      return a.start<b.start;
    });
    uint32_t end=0;
    for (const auto &body:bodies) {
      if (body.start<end)
        throw std::runtime_error("Overlapping native function ranges");
      AppendU32(data,body.start);
      AppendU32(data,body.limit);
      AppendU32(data,body.rows);
      end=body.limit;
    }
    const size_t size=data.size()+sizeof(CNativeSourceFooter);
    const size_t padding=(-(anchor_end-anchor_rows))&3;
    const size_t old=ReadLE(bins,bin_size,4);
    if (old+size+padding>UINT32_MAX)
      throw std::runtime_error("Oversized native function directory");
    AppendU32(data,size);
    AppendU32(data,anchor);
    AppendU32(data,bodies.size());
    AppendU32(data,NATIVE_SOURCE_BODIES);
    const uint32_t bin_bytes=old+padding+size;
    const uint32_t row_bytes=anchor_end-anchor_rows+padding+size;
    std::memcpy(bins.data()+bin_size,&bin_bytes,sizeof(bin_bytes));
    std::memcpy(bins.data()+anchor_rows+offsetof(CNativeSourceRows,size),
                &row_bytes,sizeof(row_bytes));
    bins.insert(bins.begin()+anchor_end,padding,0);
    bins.insert(bins.begin()+anchor_end+padding,data.begin(),data.end());
  }

  template<class Emit>
  static Bytes PackRows(const std::string &name,uint64_t start,Emit emit)
  {
    std::vector<CNativeSourceRow> rows;
    std::map<std::string,uint32_t> paths;
    Bytes strings;
    const auto add=[&](uint64_t pc,const CSourceMapLine *line) {
      uint32_t file=0;
      if (line) {
        auto [path,added]=paths.try_emplace(line->file,strings.size());
        if (added) {
          strings.insert(strings.end(),path->first.begin(),path->first.end());
          strings.push_back(0);
        }
        file=path->second;
      }
      rows.push_back({uint32_t(pc-start),line ? line->line : 0,file});
    };
    emit(add);
    const auto string_offset=sizeof(CNativeSourceRows)+rows.size()*sizeof(rows[0]);
    if (string_offset>UINT32_MAX || strings.size()>UINT32_MAX-string_offset)
      throw std::runtime_error("Oversized native source rows for "+name);
    Bytes out;
    out.reserve(string_offset+strings.size());
    AppendU32(out,NATIVE_SOURCE_ROWS);
    AppendU32(out,string_offset+strings.size());
    AppendU32(out,rows.size());
    for (const auto &row:rows) {
      AppendU32(out,row.offset);
      AppendU32(out,row.line);
      AppendU32(out,row.line ? string_offset+row.file : 0);
    }
    out.insert(out.end(),strings.begin(),strings.end());
    return out;
  }

  static Bytes Rows(const CSourceMapExport &entry,
                    const std::map<uint64_t,CSourceMapLine> &lines,
                    std::map<uint64_t,CSourceMapLine>::const_iterator first,
                    const CSourceMapLine *wrapper)
  {
    return PackRows(entry.name,entry.start,[&](const auto &add) {
      if (wrapper)
        add(entry.start,wrapper);
      else {
        const CSourceMapLine *previous=nullptr;
        uint64_t next=entry.start;
        for (auto at=first;at!=lines.end() && at->first<entry.limit;++at) {
          if (at->first>next) {
            add(next,nullptr);
            previous=nullptr;
          }
          if (!previous || at->second.line!=previous->line ||
              at->second.file!=previous->file)
            add(at->first,&at->second);
          previous=&at->second;
          next=at->first+1;
        }
        if (next<entry.limit)
          add(next,nullptr);
      }
    });
  }

  static void AppendU32(Bytes &bytes,uint32_t value)
  {
    for (unsigned byte = 0; byte < 4; ++byte)
      bytes.push_back(value >> (byte * 8));
  }

  void U32(uint32_t value)
  {
    AppendU32(bins,value);
  }
};
