#pragma once

#include "../Adam/Gr/Gr.UHPP"

struct CBootSymbols
{
  std::map<std::string, uint64_t> exports, modules;
  std::map<std::string, size_t> export_counts, module_counts;
  std::map<std::string,uint64_t> published,source_links;
  std::set<std::string> kernel_names;
  std::map<std::string, std::vector<uint64_t>> imports,resolved;
  const CBootMaps *maps=nullptr;
  char drive=0;

  std::string HeaderLink(const std::string &name,uint64_t flags,std::string path) const
  {
    if (maps && (flags&(FF__EXTERN|FF_INTERNAL)) && maps->tags.contains(name))
      path[3]=drive;
    return path;
  }
};

static std::string ReadGuestName(CMonitor &vm, uint64_t address, size_t limit = 256)
{
  Check(address >= 16, "Missing boot symbol name");
  std::string name;
  for (size_t offset = 0; offset < limit; offset += 64) {
    const auto words = ReadPhysical<8>(vm, address + offset);
    for (auto word : words)
      for (unsigned i = 0; i < 8; ++i, word >>= 8) {
        if (!(word & 255))
          return name;
        name.push_back(char(word));
      }
  }
  throw std::runtime_error("Unterminated boot symbol name");
}

using CBootBindings=std::set<std::pair<std::string,uint64_t>>;

// StartOS removes an older export when a typed definition takes its
// name. The loader still used the original address to relocate imports.
// Read those addresses from the kernel in RAM and the compiler on disc.
static void BootPublishedSymbols(CMonitor &vm,CBootSymbols &symbols,const Bytes *compiler,
                                 const CBootBindings &bindings,const std::set<std::string> &rebuilt)
{
  auto loaded=[&](const std::string &name,uint64_t value) {
    Check(symbols.kernel_names.insert(name).second,
          ("Duplicate boot export "+name).c_str());
    if (auto it=symbols.exports.find(name);it!=symbols.exports.end()) {
      Check(it->second==value && symbols.export_counts.at(name)==1,
            ("Bad boot export "+name).c_str());
      return;
    }
    // The published graphics function can be an adapter or the entry
    // assembled from GrTextBase.HC or GrAsm.HC during startup.
    auto bound=name=="SignI64" ? 0xAA : name=="ToUpper" ? 0x1E : value;
    static const std::map<std::string,std::string> labels{
        {"TextChar","_TEXT_CHAR"},{"TextLenStr","_TEXT_LEN_STR"},
        {"TextLenAttrStr","_TEXT_LEN_ATTR_STR"},{"TextLenAttr","_TEXT_LEN_ATTR"},
        {"IsPixCovered0","_IS_PIX_COVERED0"}};
    if (auto it=labels.find(name);it!=labels.end())
      bound=symbols.exports.at(it->second);
    else if (name=="GrPlot" || name=="GrPlot3" || name=="GrPlot3B" || name=="GrLine" ||
             name=="GrBlot3" || name=="GrPeek" || name=="GrHLine" || name=="GrVLine" ||
             name=="WinZBufUpdate")
      bound=symbols.exports.at("__unholyos_holyc."+name+"Guest");
    else if (name=="sprite_elem_base_sizes") {
      // MakeGr publishes the source array through sprite_source_sizes.
      // The original kernel array remains available for bounded reads.
      bound=ReadPhysical<1>(vm,symbols.exports.at("sprite_source_sizes"))[0];
      Check(bound && bound!=value && ReadPhysical<SPT_TYPES_NUM>(vm,bound)==
                ReadPhysical<SPT_TYPES_NUM>(vm,value),"Mismatched sprite element sizes");
    }
    Check(bindings.contains({name,bound}) || rebuilt.contains(name),
          ("Lost boot binding "+name).c_str());
    symbols.exports.emplace(name,value);
    ++symbols.export_counts[name];
  };
  constexpr uint64_t image=0x7C00;
  const auto header=ReadPhysical<4>(vm,image);
  Check(header[2]>=32 && header[2]<header[3] && header[3]<=0x96600-image,
        "Invalid boot export bounds");
  Bytes records;
  for (uint64_t pos=header[2];pos<header[3];pos+=512) {
    const auto words=ReadPhysical<64>(vm,image+pos);
    const auto *p=reinterpret_cast<const uint8_t *>(words.data());
    records.insert(records.end(),p,p+std::min<uint64_t>(512,header[3]-pos));
  }
  size_t at=0;
  while (at<records.size() && records[at]) {
    auto type=records[at++];
    Check((type==16 || type==17) && at+4<records.size(),"Invalid kernel export");
    const auto value=ReadLE(records,at,4);
    at+=4;
    auto start=at;
    while (at<records.size() && records[at]) ++at;
    Check(at>start && at<records.size(),"Invalid kernel export name");
    loaded(std::string(records.begin()+start,records.begin()+at),
           type==16 ? image+32+value : value);
    ++at;
  }
  Check(at<records.size(),"Missing kernel patch terminator");
  if (compiler) {
    auto base=symbols.modules.at("/Compiler/Compiler")+32;
    for (const auto &rec:CompilerRecords(*compiler))
      if (rec.type==16 || rec.type==17)
        loaded(rec.name,rec.type==16 ? base+rec.value : rec.value);
  }
  for (const auto &name:compiler_doc_imports)
    if (auto key=std::string(name);!symbols.exports.contains(key) && symbols.published.contains(key))
      loaded(key,symbols.published.at(key));
    else
      symbols.kernel_names.insert(key);
}

static CBootSymbols ReadBootSymbols(CMonitor &vm,const Bytes *compiler=nullptr,
                                    const std::set<std::string> &edits={})
{
  CBootSymbols symbols;
  CBootBindings bindings;
  std::set<std::string> rebuilt;
  std::set<uint64_t> seen, tables;
  auto table = ReadPhysical<1>(vm, 0x100300 + 0x3D0)[0];
  Check(table, "Missing boot hash table");
  while (table) {
    Check(table >= 16 && tables.size() < 16 && tables.insert(table).second,
          "Invalid or cyclic boot hash table chain");
    const auto header = ReadPhysical<4>(vm, table);
    Check(header[1] == 1023 && !header[2] && header[3],
          "Invalid boot hash table during compiler validation");
    for (size_t i = 0; i < 1024; i += 64) {
      const auto buckets = ReadPhysical<64>(vm, header[3] + i * 8);
      for (auto address : buckets)
        while (address) {
          Check(seen.size() < 16384, "Boot symbol tables exceed 16384 entries");
          Check(address >= 16 && seen.insert(address).second,
                "Invalid or repeated compiler symbol address");
          const auto entry = ReadPhysical<4>(vm, address);
          const auto type = uint32_t(entry[2]) & 0x1FFFF;
          if (type==HTT_FUN || type==HTT_GLBL_VAR) {
            const auto offset=type==HTT_FUN ? offsetof(CHashFun,exe_addr) :
                                               offsetof(CHashGlblVar,data_addr);
            const auto name=ReadGuestName(vm,entry[1]);
            const auto value=ReadPhysical<1>(vm,address+offset)[0];
            bindings.emplace(name,value);
            symbols.published.emplace(name,value);
            symbols.source_links.emplace(name,entry[3]);
            if (!edits.empty() && type==HTT_FUN && entry[3] && value) {
              const auto link=ReadGuestName(vm,entry[3]);
              const auto line=link.rfind(',');
              if (link.starts_with("FL:") && line!=std::string::npos && line>5 &&
                  edits.contains(link.substr(5,line-5))) {
                const auto map=ReadPhysical<1>(vm,address+offsetof(CHashSrcSym,dbg_info))[0];
                if (map && ReadPhysical<1>(vm,map+offsetof(CDbgInfo,body),'w')[0]==value)
                  rebuilt.insert(name);
              }
            }
          } else if ((!type && entry[1]) || type == 1 || type == 2 || type == 0x4000) {
            const auto name = ReadGuestName(vm, entry[1]);
            if (type == 1) {
              symbols.exports.emplace(name, ReadPhysical<1>(vm, address + 64)[0]);
              ++symbols.export_counts[name];
            } else if (type == 0x4000) {
              symbols.modules.emplace(name, ReadPhysical<1>(vm, address + 24)[0]);
              ++symbols.module_counts[name];
            } else if (type==2)
              symbols.imports[name].push_back(address);
            else if (CompilerDocImport(name))
              symbols.resolved[name].push_back(address);
          }
          address = entry[0];
        }
    }
    table = header[0];
  }
  std::cout << "Checked " << seen.size() << " boot symbols across "
            << tables.size() << " hash tables\n";
  if (edits.contains("/Adam/Gr/GrInitB.HC"))
    for (const auto *name:{"GrSetUpTables","WinZBufFill","WinZBufUpdate","GrInit2"})
      Check(rebuilt.contains(name),("Lost edited graphics function "+std::string(name)).c_str());
  if (!symbols.published.empty())
    BootPublishedSymbols(vm,symbols,compiler,bindings,rebuilt);
  return symbols;
}

// Match SYS_HASH_STR in Kernel/KHashA.HC without modifying the guest's
// use counts. StartOS replaces matching exports with the typed headers.
static constexpr uint64_t BootSymbolHash(std::string_view name)
{
  uint64_t hash=0;
  for (unsigned char ch:name)
    hash=std::rotl(hash,1)+ch;
  return hash+(hash>>16)+((hash>>15)&1);
}

static_assert(BootSymbolHash("TempleOS")==0x5DC5);

static uint64_t ReadBootExport(CMonitor &vm,std::string_view name)
{
  std::set<uint64_t> seen,tables;
  auto table=ReadPhysical<1>(vm,0x100300+0x3D0)[0];
  Check(table,"Missing boot hash table");
  while (table) {
    Check(table>=16 && tables.size()<16 && tables.insert(table).second,
          "Invalid or cyclic boot hash table chain");
    const auto header=ReadPhysical<4>(vm,table);
    Check(header[1]==1023 && !header[2] && header[3],
          "Invalid boot hash table during export lookup");
    auto address=ReadPhysical<1>(vm,header[3]+(BootSymbolHash(name)&header[1])*8)[0];
    while (address) {
      Check(address>=16 && seen.size()<8192 && seen.insert(address).second,
            "Invalid compiler symbol chain");
      const auto entry=ReadPhysical<3>(vm,address);
      const auto type=uint32_t(entry[2])&HTG_TYPE_MASK;
      if ((type==HTT_EXPORT_SYS_SYM || type==HTT_FUN || type==HTT_GLBL_VAR) &&
          ReadGuestName(vm,entry[1])==name) {
        const auto offset=type==HTT_FUN ? offsetof(CHashFun,exe_addr) :
                          type==HTT_GLBL_VAR ? offsetof(CHashGlblVar,data_addr) :
                          offsetof(CHashExport,val);
        return ReadPhysical<1>(vm,address+offset)[0];
      }
      address=entry[0];
    }
    table=header[0];
  }
  throw std::runtime_error("Missing boot export "+std::string(name));
}
