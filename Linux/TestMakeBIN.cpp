#include "../Kernel/KernelA.UHPP"
#include "../Compiler/Native/NativeLink.UHPP"
#include "BootMedia.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <elf.h>
#include <fcntl.h>
#include <iostream>
#include <map>
#include <set>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>

static void Check(bool okay, const std::string &message)
{
  if (!okay)
    throw std::runtime_error(message);
}

extern "C" uint8_t *NativeLinkAlloc(size_t size,void *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" void NativeLinkFree(void *ptr)
{
  std::free(ptr);
}

static void CheckNativeLink(const Bytes &object,const Bytes &bindings,
                            const Bytes *expected,const std::string &name)
{
  size_t size=1;
  int64_t error=-1;
  auto *bytes=NativeLinkCpp(object.data(),object.size(),
      reinterpret_cast<const char *>(bindings.data()),bindings.size(),
      &size,&error,nullptr);
  const bool okay=expected ? bytes && error==NL_OK && size==expected->size() &&
      std::equal(expected->begin(),expected->end(),bytes) :
      !bytes && error!=NL_OK && !size;
  NativeLinkFree(bytes);
  Check(okay,"Native linker disagrees with MakeBIN: "+name+
      " (error "+std::to_string(error)+")");
}

template <class T> static T ReadRecord(const Bytes &bytes, size_t offset)
{
  Check(offset <= bytes.size() && sizeof(T) <= bytes.size() - offset,
        "Truncated test input record");
  T record;
  std::memcpy(&record, bytes.data() + offset, sizeof(record));
  return record;
}

template <class T>
static void WriteRecord(Bytes &bytes, size_t offset, const T &record)
{
  Check(offset <= bytes.size() && sizeof(T) <= bytes.size() - offset,
        "Test mutation is outside the input");
  std::memcpy(bytes.data() + offset, &record, sizeof(record));
}

static void FileWrite(const std::filesystem::path &path, const Bytes &bytes)
{
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  Check(file && file.write(reinterpret_cast<const char *>(bytes.data()),
                           static_cast<std::streamsize>(bytes.size())),
        "Cannot write " + path.string());
}

static std::string ReadString(const Bytes &bytes, size_t offset, size_t end)
{
  Check(offset < end && end <= bytes.size(), "Invalid string bounds");
  auto first = bytes.begin() + offset;
  auto last = std::find(first, bytes.begin() + end, uint8_t{0});
  Check(last != bytes.begin() + end, "Unterminated string");
  return std::string(first, last);
}

static int Run(const std::filesystem::path &tool,
               const std::vector<std::string> &arguments,
               const std::filesystem::path &log,
               const char *epoch=nullptr)
{
  std::vector<std::string> storage{tool.string()};
  storage.insert(storage.end(), arguments.begin(), arguments.end());
  std::vector<char *> argv;
  for (auto &argument : storage)
    argv.push_back(argument.data());
  argv.push_back(nullptr);
  pid_t child = fork();
  Check(child >= 0, "Cannot start MakeBIN");
  if (!child) {
    if (epoch && setenv("SOURCE_DATE_EPOCH",epoch,1)!=0)
      _exit(126);
    int fd = open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0 || dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0)
      _exit(126);
    close(fd);
    execv(argv[0], argv.data());
    _exit(127);
  }
  int status;
  pid_t result;
  do {
    result = waitpid(child, &status, 0);
  } while (result < 0 && errno == EINTR);
  Check(result == child && WIFEXITED(status),
        "MakeBIN did not exit normally; see " + log.string());
  return WEXITSTATUS(status);
}

static void CheckModule(const Bytes &bytes,bool alias=false,bool narrow=false)
{
  const auto header = ReadRecord<CBinFile>(bytes, 0);
  Check(header.jmp == 0x1EEB && header.reserved == 0 &&
            header.bin_signature == BIN_SIGNATURE_VAL &&
            header.org == INVALID_PTR && header.file_size == bytes.size() &&
            !(header.file_size & 15) && header.module_align_bits >= 6 &&
            header.module_align_bits < 31 &&
            header.patch_table_offset > BIN_HEADER_SIZE &&
            header.patch_table_offset < bytes.size(),
        "Unexpected relocatable TOSB header");
  size_t payload = header.patch_table_offset - BIN_HEADER_SIZE;
  size_t at = header.patch_table_offset, mains = 0, absolute = 0;
  size_t direct_imports = 0, function_pointers = 0, data_pointers = 0;
  std::map<std::string, size_t> exports;
  std::set<size_t> patched;
  std::set<std::string> imports, imports32;
  std::string current_import;
  auto Patch = [&](size_t offset, size_t width) {
    Check(offset <= payload && width <= payload - offset,
          "TOSB patch exceeds the module payload");
    for (size_t i = 0; i < width; i++)
      Check(patched.insert(offset + i).second, "TOSB patches overlap");
  };
  while (at < bytes.size() && bytes[at] != IET_END) {
    uint8_t type = bytes[at++];
    uint32_t value = ReadLE(bytes, at, 4);
    at += 4;
    auto name = ReadString(bytes, at, bytes.size());
    at += name.size() + 1;
    if (type == IET_REL_I32 || type == IET_IMM_U32 || type == IET_IMM_I64) {
      if (!name.empty())
        current_import = name;
      Check(current_import == "_STRCMP" || current_import == "char_bmp_alpha",
            "Unexpected or missing import name");
      imports.insert(current_import);
      Patch(value, type == IET_IMM_I64 ? 8 : 4);
      if (type == IET_IMM_U32) {
        Check(narrow && imports32.insert(current_import).second &&
                  payload-value>=8 && !ReadLE(bytes,BIN_HEADER_SIZE+value,4) &&
                  ReadLE(bytes,BIN_HEADER_SIZE+value+4,4)==0x76543210,
              "The four-byte import changed its neighbor or used the wrong group");
      }
      if (type == IET_REL_I32) {
        Check(current_import == "_STRCMP",
              "Data was imported as a direct call");
        direct_imports++;
      } else if (current_import == "_STRCMP")
        function_pointers++;
      else
        data_pointers++;
      continue;
    }
    current_import.clear();
    if (type == IET_REL32_EXPORT) {
      Check((name == "HostModuleResult" || name == "HostModuleAnchor" ||
             (alias && name=="host_module_result")) &&
                value < payload && exports.emplace(name, value).second,
            "Unexpected or duplicate module export");
    } else if (type == IET_MAIN) {
      Check(name.empty() && value < payload, "Invalid module entry point");
      mains++;
    } else if (type == IET_ABS_ADDR) {
      Check(name.empty() && value > 0 &&
                value <= (bytes.size() - at) / sizeof(uint32_t),
            "Invalid absolute-address table");
      for (uint32_t i = 0; i < value; i++, at += 4) {
        size_t offset = ReadLE(bytes, at, 4);
        Patch(offset, 8);
        Check(ReadLE(bytes, BIN_HEADER_SIZE + offset, 8) < payload,
              "Internal pointer does not address the module payload");
        absolute++;
      }
    } else
      throw std::runtime_error("Unexpected TOSB record type");
  }
  Check(at < bytes.size() && bytes[at] == IET_END && bytes.size() - at <= 16 &&
            std::all_of(
                bytes.begin() + at, bytes.end(),
                [](uint8_t value) { return value == 0; }) &&
            mains == 1 && exports.size() == (alias?3U:2U) && imports.size() == 2 &&
            absolute >= 2 && direct_imports && function_pointers &&
            data_pointers >= 2 && (!narrow || imports32 == imports),
        "Module omitted a required entry, export, import, or relocation");
  if (alias)
    Check(exports.at("HostModuleResult")==exports.at("host_module_result"),
          "The data alias has a different address");
  for (auto [name, width] : {std::pair{"HostModuleResult", size_t{8}},
                             std::pair{"HostModuleAnchor", size_t{40}}}) {
    size_t offset = exports.at(name);
    Check(width <= payload - offset &&
              std::all_of(bytes.begin() + BIN_HEADER_SIZE + offset,
                          bytes.begin() + BIN_HEADER_SIZE + offset + width,
                          [](uint8_t value) { return value == 0; }),
          std::string(name) + " was not initialized to zero");
  }
}

static Elf64_Shdr Section(const Bytes &object, size_t index)
{
  auto header = ReadRecord<Elf64_Ehdr>(object, 0);
  Check(index < header.e_shnum && header.e_shentsize == sizeof(Elf64_Shdr),
        "Invalid fixture section index");
  return ReadRecord<Elf64_Shdr>(object,
                                header.e_shoff + index * sizeof(Elf64_Shdr));
}

struct CRelocation
{
  size_t offset, symbol_offset, symbol_count, string_size, target_size, field;
};

static CRelocation FindRelocation(const Bytes &object, std::string_view name,
                                  uint32_t type)
{
  auto header = ReadRecord<Elf64_Ehdr>(object, 0);
  for (size_t i = 0; i < header.e_shnum; i++) {
    auto section = Section(object, i);
    if (section.sh_type != SHT_RELA)
      continue;
    auto symbols = Section(object, section.sh_link);
    auto strings = Section(object, symbols.sh_link);
    for (size_t at = section.sh_offset;
         at < section.sh_offset + section.sh_size; at += sizeof(Elf64_Rela)) {
      auto relocation = ReadRecord<Elf64_Rela>(object, at);
      size_t symbol_offset = symbols.sh_offset +
                             ELF64_R_SYM(relocation.r_info) * sizeof(Elf64_Sym);
      auto symbol = ReadRecord<Elf64_Sym>(object, symbol_offset);
      if (symbol.st_shndx == SHN_UNDEF &&
          ELF64_R_TYPE(relocation.r_info) == type &&
          ReadString(object, strings.sh_offset + symbol.st_name,
                     strings.sh_offset + strings.sh_size) == name)
        return {at, symbol_offset, symbols.sh_size / sizeof(Elf64_Sym),
                strings.sh_size, Section(object, section.sh_info).sh_size,
                Section(object, section.sh_info).sh_offset+relocation.r_offset};
    }
  }
  throw std::runtime_error("Fixture is missing a required ELF relocation");
}

static std::string Replace(std::string text, std::string_view from,
                           std::string_view to)
{
  auto at = text.find(from);
  Check(at != std::string::npos, "Fixture binding to replace was not found");
  text.replace(at, from.size(), to);
  return text;
}

static void CheckNativeMulti(const Bytes &cpp,const Bytes &as,const Bytes &combined,
                             const Bytes &binding_bytes,const Bytes &host_image)
{
  const auto *bindings=reinterpret_cast<const char *>(binding_bytes.data());
  auto Link=[&](const std::vector<CNativeLinkObject> &objects,
                 CNativeLinkError expected,const char *manifest,size_t length) {
    size_t size=123;
    int64_t error=-1;
    auto *body=NativeLinkObjectsCpp(objects.data(),objects.size(),manifest,length,
                                    &size,&error,nullptr);
    Bytes result;
    if (body) result.assign(body,body+size);
    NativeLinkFree(body);
    Check(error==expected && (expected==NL_OK?!result.empty():!size && result.empty()),
          "Unexpected multi-object status "+std::to_string(error)+
          ", expected "+std::to_string(expected));
    return result;
  };
  const CNativeLinkObject c{cpp.data(),cpp.size()},a{as.data(),as.size()},
                          joined{combined.data(),combined.size()};
  auto Test=[&](const std::vector<CNativeLinkObject> &objects,CNativeLinkError expected) {
    return Link(objects,expected,bindings,binding_bytes.size());
  };
  Check(Test({joined},NL_OK)==host_image,"One-object wrapper changed TOSB bytes");
  const auto module=Test({c,a},NL_OK);
  CheckModule(module);
  CheckModule(Test({a,c},NL_OK));
  Check(Test({c,a},NL_OK)==module,"Multi-object output is not deterministic");
  Test({},NL_HEADER);
  Test(std::vector<CNativeLinkObject>(NATIVE_LINK_MAX_OBJECTS+1,c),NL_HEADER);
  Test({c,c,a},NL_SYMBOL);
  Test({c,{as.data(),1}},NL_HEADER);
  const auto bad_import=Replace(std::string(binding_bytes.begin(),binding_bytes.end()),
                                "import data char_bmp_alpha char_bmp_alpha","");
  Link({c,a},NL_RELOCATION,bad_import.data(),bad_import.size());
  const auto internal_import=std::string(binding_bytes.begin(),binding_bytes.end())+
      "\nimport holyc HostModuleRun HostModuleRun\n";
  Link({c,a},NL_BINDING,internal_import.data(),internal_import.size());
  const auto rel=FindRelocation(as,"_STRCMP",R_X86_64_PC32);
  auto bad=as;
  auto relocation=ReadRecord<Elf64_Rela>(bad,rel.offset);
  // This index is outside this object's symbol table, but within the
  // combined table. It must never resolve to a symbol in the next object.
  relocation.r_info=ELF64_R_INFO(rel.symbol_count,R_X86_64_PC32);
  WriteRecord(bad,rel.offset,relocation);
  Test({{bad.data(),bad.size()},c},NL_RELOCATION);
  bad=as;
  auto symbol=ReadRecord<Elf64_Sym>(bad,rel.symbol_offset);
  symbol.st_info=ELF64_ST_INFO(STB_WEAK,ELF64_ST_TYPE(symbol.st_info));
  WriteRecord(bad,rel.symbol_offset,symbol);
  // A weak declaration may still use an explicit required import. The C++
  // object also has a strong undefined declaration of the same name.
  CheckModule(Test({c,{bad.data(),bad.size()}},NL_OK));
  CheckModule(Test({{bad.data(),bad.size()},c},NL_OK));
  bad=as;
  const auto internal=FindRelocation(as,"HostModuleRun",R_X86_64_PC32);
  symbol=ReadRecord<Elf64_Sym>(bad,internal.symbol_offset);
  symbol.st_info=ELF64_ST_INFO(STB_GLOBAL,STT_OBJECT);
  WriteRecord(bad,internal.symbol_offset,symbol);
  Test({c,{bad.data(),bad.size()}},NL_SYMBOL);
  bad=as;
  auto header=ReadRecord<Elf64_Ehdr>(bad,0);
  for (size_t i=1;i<header.e_shnum;i++) {
    auto section=Section(bad,i);
    if (section.sh_flags&SHF_ALLOC) {
      section.sh_flags|=SHF_GROUP;
      WriteRecord(bad,header.e_shoff+i*sizeof(Elf64_Shdr),section);
      break;
    }
  }
  Test({c,{bad.data(),bad.size()}},NL_SECTION);
  std::cout<<"Verified separate-object TOSB patches, both input orders, "
             "determinism and malformed inputs.\n";
}

static void CheckNativeWeak(const std::filesystem::path &tool,
                            const std::filesystem::path &fixtures,
                            const std::filesystem::path &manifest,
                            const std::filesystem::path &directory)
{
  std::filesystem::create_directories(directory);
  const auto bindings=FileRead(manifest);
  for (const char *name:{"WeakFirst","WeakSecond","WeakStrong"}) {
    const auto object=FileRead(fixtures/(std::string(name)+".o"));
    const auto expected=FileRead(fixtures/(std::string(name)+".BIN"));
    CheckNativeLink(object,bindings,&expected,name);
  }
  const auto entry=FileRead(fixtures/"NativeWeakEntry.asm.o"),
      consumer=FileRead(fixtures/"NativeWeakConsumer.cpp.o"),
      first=FileRead(fixtures/"NativeWeakFirst.cpp.o"),
      second=FileRead(fixtures/"NativeWeakSecond.cpp.o"),
      strong=FileRead(fixtures/"NativeWeakStrong.cpp.o"),
      required=FileRead(fixtures/"NativeWeakRequired.cpp.o"),
      direct=FileRead(fixtures/"NativeWeakDirect.cpp.o");
  auto View=[](const Bytes &bytes) {
    return CNativeLinkObject{bytes.data(),bytes.size()};
  };
  auto Link=[&](std::initializer_list<CNativeLinkObject> objects,
                 CNativeLinkError expected) {
    size_t size=1;
    int64_t error=-1;
    auto *body=NativeLinkObjectsCpp(objects.begin(),objects.size(),
        reinterpret_cast<const char *>(bindings.data()),bindings.size(),
        &size,&error,nullptr);
    Bytes result;
    if (body) result.assign(body,body+size);
    NativeLinkFree(body);
    Check(error==expected && (expected==NL_OK?!result.empty():!size && result.empty()),
          "Unexpected weak-link status "+std::to_string(error)+
          ", expected "+std::to_string(expected));
    return result;
  };
  const auto e=View(entry),c=View(consumer),f=View(first),s=View(second),
             g=View(strong),r=View(required),d=View(direct);
  const auto module=Link({e,c,f,s},NL_OK);
  Check(Link({e,c,f,s},NL_OK)==module,"Weak resolution is not deterministic");
  Link({e,c,s,f},NL_OK);
  Link({e,c,f,g,s},NL_OK);
  Link({e,c,g,f,s},NL_OK);
  Link({e,c,g,f,s,g},NL_SYMBOL);
  Link({e,c,f,s,r},NL_RELOCATION);
  Link({e,r,f,s,c},NL_RELOCATION);
  Link({e,c,f,s,d},NL_RELOCATION);

  // An explicit import of an otherwise undefined weak function is required
  // at load time. It must agree with the host converter's patch table.
  const auto input=fixtures/"WeakFirst.o",output=directory/"weak.BIN";
  const auto imported=directory/"required.bindings";
  std::string text(bindings.begin(),bindings.end());
  text+="\nimport holyc WeakAbsent WeakAbsent\n";
  const Bytes import_bytes(text.begin(),text.end());
  FileWrite(imported,import_bytes);
  Check(Run(tool,{input.string(),imported.string(),output.string()},
            directory/"explicit-weak.log")==0,"Explicit weak import failed");
  const auto imported_module=FileRead(output);
  CheckNativeLink(FileRead(input),import_bytes,&imported_module,"explicit weak import");
  const auto header=ReadRecord<CBinFile>(imported_module,0);
  Check(header.patch_table_offset<imported_module.size(),"Invalid weak import patch table");
  const std::string_view patches(
      reinterpret_cast<const char *>(imported_module.data()+header.patch_table_offset),
      imported_module.size()-header.patch_table_offset);
  Check(patches.find("WeakAbsent")!=std::string_view::npos,
        "Explicit weak import was not retained in the load-time patches");

  const Bytes retained{'o','l','d'};
  const auto joined=FileRead(input);
  const auto loc=FindRelocation(joined,"WeakMissing",R_X86_64_64);
  for (const auto &[kind,type]:{
           std::pair{"pc32",R_X86_64_PC32},std::pair{"plt32",R_X86_64_PLT32}}) {
    auto bad=joined;
    auto rel=ReadRecord<Elf64_Rela>(bad,loc.offset);
    rel.r_info=ELF64_R_INFO(ELF64_R_SYM(rel.r_info),type);
    rel.r_addend=-4;
    WriteRecord(bad,loc.offset,rel);
    const auto path=directory/(std::string(kind)+".o");
    const auto log=directory/(std::string(kind)+".log");
    FileWrite(path,bad);
    FileWrite(output,retained);
    Check(Run(tool,{path.string(),manifest.string(),output.string()},log)!=0 &&
          FileRead(output)==retained,"MakeBIN accepted direct undefined weak relocation");
    const auto diagnostic=FileRead(log);
    Check(std::string(diagnostic.begin(),diagnostic.end()).find(
              "cannot relocate a direct displacement to an undefined weak symbol")
              !=std::string::npos,"Unexpected weak relocation diagnostic");
    CheckNativeLink(bad,bindings,nullptr,kind);
  }
  std::cout<<"Verified weak ELF bindings, one-object byte equality, input order, "
             "duplicate strong and unresolved strong/weak relocation errors.\n";
}

int main(int argc, char **argv)
{
  if (argc==6 && std::string_view(argv[1])=="--weak") {
    try {
      CheckNativeWeak(std::filesystem::absolute(argv[2]),
                      std::filesystem::absolute(argv[3]),
                      std::filesystem::absolute(argv[4]),
                      std::filesystem::absolute(argv[5]));
      return 0;
    } catch (const std::exception &error) {
      std::cerr<<"TestMakeBIN: "<<error.what()<<'\n';
      return 1;
    }
  }
  if (argc != 5 && argc != 7) {
    std::cerr
        << "Usage: " << argv[0]
        << " MakeBIN HostModuleProbe.o HostModuleProbe.bindings output-dir [cpp.o asm.o]\n";
    return 2;
  }
  try {
    auto tool = std::filesystem::absolute(argv[1]);
    auto input = std::filesystem::absolute(argv[2]);
    auto binding_path = std::filesystem::absolute(argv[3]);
    auto directory = std::filesystem::absolute(argv[4]);
    std::filesystem::create_directories(directory);
    const auto time_log=directory/"compile-time.log";
    for (const auto &[epoch,expected]:{
             std::pair{"1","0xafaa70000c22e\n"},
             std::pair{"86400","0xafaa800000000\n"},
             std::pair{"1735732800","0xb492080000000\n"}}) {
      Check(Run(tool,{"--kernel-compile-time"},time_log,epoch)==0,
            "MakeBIN could not encode the kernel timestamp");
      const auto report=FileRead(time_log);
      Check(std::string(report.begin(),report.end())==expected,
            "Incorrect CDate kernel timestamp");
    }
    for (const char *epoch:{"-1","123x","18446744073709551615"})
      Check(Run(tool,{"--kernel-compile-time"},time_log,epoch)==1,
            "MakeBIN accepted an invalid build date");
    auto output = directory / "valid module.BIN";
    auto log = directory / "valid.log";
    Check(Run(tool, {input.string(), binding_path.string(), output.string()},
              log) == 0,
          "Valid module conversion failed; see " + log.string());
    auto module = FileRead(output);
    CheckModule(module);
    Check(Run(tool, {input.string(), binding_path.string(), output.string()},
              directory / "repeat.log") == 0 &&
              FileRead(output) == module,
          "Repeated module conversion changed the bytes");

    const auto object = FileRead(input);
    auto binding_bytes = FileRead(binding_path);
    CheckNativeLink(object,binding_bytes,&module,"valid module");
    if (argc==7)
      CheckNativeMulti(FileRead(argv[5]),FileRead(argv[6]),object,binding_bytes,module);
    std::string bindings(binding_bytes.begin(), binding_bytes.end());
    std::erase(bindings, '\r');
    const auto aliases=bindings+"\nexport HostModuleResult host_module_result\n";
    const Bytes alias_bytes(aliases.begin(),aliases.end());
    auto alias_path=directory/"aliases.bindings",alias_output=directory/"aliases.BIN";
    FileWrite(alias_path,alias_bytes);
    Check(Run(tool,{input.string(),alias_path.string(),alias_output.string()},
              directory/"aliases.log")==0,"Module data alias was rejected");
    auto alias_module=FileRead(alias_output);
    CheckModule(alias_module,true);
    CheckNativeLink(object,alias_bytes,&alias_module,"module data alias");
    const Bytes retained{'E', 'x', 'i', 's', 't', 'i', 'n', 'g', 0, 0xFF, 0xA5};
    auto rejected_output = directory / "preserved.BIN";
    size_t rejected = 0;
    auto Reject = [&](const std::string &name,
                      const std::filesystem::path &bad_input,
                      const std::filesystem::path &bad_bindings) {
      FileWrite(rejected_output, retained);
      Check(Run(tool,
                {bad_input.string(), bad_bindings.string(),
                 rejected_output.string()},
                directory / (name + ".log")) != 0,
            "MakeBIN accepted " + name);
      Check(FileRead(rejected_output) == retained,
            "MakeBIN replaced existing output after rejecting " + name);
      if (std::filesystem::exists(bad_bindings))
        CheckNativeLink(FileRead(bad_input),FileRead(bad_bindings),nullptr,name);
      rejected++;
    };
    auto RejectObject = [&](const std::string &name, const Bytes &bad) {
      auto path = directory / (name + ".o");
      FileWrite(path, bad);
      Reject(name, path, binding_path);
    };
    auto RejectBindings = [&](const std::string &name, const std::string &bad) {
      auto path = directory / (name + ".bindings");
      FileWrite(path, Bytes(bad.begin(), bad.end()));
      Reject(name, input, path);
    };
    auto RejectHeader = [&](const std::string &name, auto change) {
      auto bad = object;
      auto header = ReadRecord<Elf64_Ehdr>(bad, 0);
      change(header);
      WriteRecord(bad, 0, header);
      RejectObject(name, bad);
    };

    RejectObject("empty", {});
    RejectObject(
        "truncated-header",
        Bytes(object.begin(), object.begin() + sizeof(Elf64_Ehdr) - 1));
    auto header = ReadRecord<Elf64_Ehdr>(object, 0);
    size_t section_end = header.e_shoff + header.e_shnum * sizeof(Elf64_Shdr);
    Check(section_end <= object.size(), "Fixture section table is truncated");
    RejectObject("truncated-sections",
                 Bytes(object.begin(), object.begin() + section_end - 1));
    RejectHeader("bad-magic", [](auto &h) { h.e_ident[EI_MAG0] = 0; });
    RejectHeader("wrong-machine", [](auto &h) { h.e_machine = EM_386; });
    RejectHeader("wrong-endian",
                 [](auto &h) { h.e_ident[EI_DATA] = ELFDATA2MSB; });
    RejectHeader("not-relocatable", [](auto &h) { h.e_type = ET_EXEC; });
    RejectHeader("overflow-sections", [](auto &h) { h.e_shoff = UINT64_MAX; });

    size_t allocated = 0;
    for (size_t i = 1; i < header.e_shnum && !allocated; i++) {
      auto section = Section(object, i);
      if (section.sh_type == SHT_PROGBITS && (section.sh_flags & SHF_ALLOC) &&
          section.sh_size)
        allocated = i;
    }
    Check(allocated != 0, "Fixture has no allocated data or code");
    auto RejectSection = [&](const std::string &name, auto change) {
      auto bad = object;
      auto section = Section(bad, allocated);
      change(section);
      WriteRecord(bad, header.e_shoff + allocated * sizeof(Elf64_Shdr),
                  section);
      RejectObject(name, bad);
    };
    RejectSection("overflow-section",
                  [](auto &s) { s.sh_offset = UINT64_MAX; });
    RejectSection("invalid-alignment", [](auto &s) { s.sh_addralign = 3; });
    RejectSection("tls-section", [](auto &s) { s.sh_flags |= SHF_TLS; });
    RejectSection("allocated-note", [](auto &s) { s.sh_type = SHT_NOTE; });
    RejectSection("init-array", [](auto &s) { s.sh_type = SHT_INIT_ARRAY; });

    auto absolute = FindRelocation(object, "_STRCMP", R_X86_64_64);
    auto relative = FindRelocation(object, "_STRCMP", R_X86_64_PC32);
    auto RejectRelocation = [&](const std::string &name,
                                const CRelocation &location, auto change) {
      auto bad = object;
      auto relocation = ReadRecord<Elf64_Rela>(bad, location.offset);
      change(relocation);
      WriteRecord(bad, location.offset, relocation);
      RejectObject(name, bad);
    };
    RejectRelocation("external-addend", absolute,
                     [](auto &r) { r.r_addend = 8; });
    RejectRelocation("external-relative-addend", relative,
                     [](auto &r) { r.r_addend = -3; });
    // Keep the original fixture intact. Put a sentinel in the four bytes
    // following each imported address and check it in both linker outputs.
    auto narrow=object;
    for (auto name:{"_STRCMP","char_bmp_alpha"}) {
      const auto site=FindRelocation(object,name,R_X86_64_64);
      auto r=ReadRecord<Elf64_Rela>(object,site.offset);
      r.r_info=ELF64_R_INFO(ELF64_R_SYM(r.r_info),R_X86_64_32);
      WriteRecord(narrow,site.offset,r);
      WriteRecord(narrow,site.field,uint64_t{0x76543210FFFFFFFF});
    }
    const auto input32=directory/"imports32.o",output32=directory/"imports32.BIN";
    FileWrite(input32,narrow);
    Check(Run(tool,{input32.string(),binding_path.string(),output32.string()},
              directory/"imports32.log")==0,"MakeBIN rejected unsigned 32-bit imports");
    const auto module32=FileRead(output32);
    CheckModule(module32,false,true);
    CheckNativeLink(narrow,binding_bytes,&module32,"four-byte function and data imports");
    RejectRelocation("external-absolute32-addend",absolute,[](auto &r) {
      r.r_info=ELF64_R_INFO(ELF64_R_SYM(r.r_info),R_X86_64_32);
      r.r_addend=4;
    });
    RejectRelocation("external-signed32",absolute,[](auto &r) {
      r.r_info=ELF64_R_INFO(ELF64_R_SYM(r.r_info),R_X86_64_32S);
    });
    RejectRelocation("unsupported-relocation", absolute, [](auto &r) {
      r.r_info = ELF64_R_INFO(ELF64_R_SYM(r.r_info), R_X86_64_COPY);
    });
    RejectRelocation("invalid-symbol", absolute, [&](auto &r) {
      r.r_info = ELF64_R_INFO(absolute.symbol_count, ELF64_R_TYPE(r.r_info));
    });
    RejectRelocation("outside-section", absolute,
                     [&](auto &r) { r.r_offset = absolute.target_size; });
    auto bad_symbol = object;
    auto symbol = ReadRecord<Elf64_Sym>(bad_symbol, absolute.symbol_offset);
    symbol.st_name = absolute.string_size;
    WriteRecord(bad_symbol, absolute.symbol_offset, symbol);
    RejectObject("invalid-symbol-name", bad_symbol);

    RejectBindings("missing-entry",
                   Replace(bindings, "entry HostModuleMain\n", ""));
    RejectBindings("duplicate-entry", bindings + "entry HostModuleMain\n");
    RejectBindings("unknown-entry",
                   Replace(bindings, "entry HostModuleMain", "entry Missing"));
    RejectBindings("data-entry", Replace(bindings, "entry HostModuleMain",
                                         "entry HostModuleResult"));
    RejectBindings(
        "missing-import",
        Replace(bindings, "import data char_bmp_alpha char_bmp_alpha\n", ""));
    RejectBindings("unused-import", bindings + "import data Missing Missing\n");
    RejectBindings("native-without-namespace",
                   Replace(bindings, "import holyc _STRCMP _STRCMP",
                           "import native _STRCMP _STRCMP"));
    RejectBindings("unknown-export", bindings + "export Missing Missing\n");
    RejectBindings("duplicate-export",
                   bindings + "export HostModuleResult HostModuleResult\n");
    RejectBindings("duplicate-guest-name",
                   bindings+"export HostModuleAnchor HostModuleResult\n");
    RejectBindings("imported-export",
                   bindings+"export char_bmp_alpha bitmap\n");
    RejectBindings("unknown-directive", bindings + "unrecognized value\n");
    auto missing_bindings = directory / "missing.bindings";
    Check(!std::filesystem::exists(missing_bindings),
          "Missing-file test path already exists");
    Reject("missing-bindings-file", input, missing_bindings);

    std::cout << "Verified host ELF module conversion, TOSB bounds, "
              << rejected
              << " rejection cases, and preservation of existing output.\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << "TestMakeBIN: " << error.what() << '\n';
    return 1;
  }
}
