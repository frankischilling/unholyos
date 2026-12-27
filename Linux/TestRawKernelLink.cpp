#include "../Compiler/Native/NativeLink.UHPP"
#include "../Compiler/Native/NativeKernelImage.UHPP"
#include "../Kernel/KernelA.UHPP"
#include "BootMedia.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <elf.h>
#include <iostream>
#include <memory>

extern "C" uint8_t *NativeLinkAlloc(size_t size,void *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" void NativeLinkFree(void *ptr)
{
  std::free(ptr);
}

extern "C" uint8_t *KernelImageAlloc(size_t size,void *heap)
{
  return NativeLinkAlloc(size,heap);
}

extern "C" void KernelImageFree(void *ptr)
{
  NativeLinkFree(ptr);
}

template<class T>
static T Record(const Bytes &bytes,size_t offset)
{
  if (offset>bytes.size() || sizeof(T)>bytes.size()-offset)
    throw std::runtime_error("Truncated test ELF record");
  T value;
  std::memcpy(&value,bytes.data()+offset,sizeof(value));
  return value;
}

template<class T>
static void Store(Bytes &bytes,size_t offset,const T &value)
{
  if (offset>bytes.size() || sizeof(T)>bytes.size()-offset)
    throw std::runtime_error("Truncated test ELF mutation");
  std::memcpy(bytes.data()+offset,&value,sizeof(value));
}

static size_t SectionOffset(const Bytes &elf,unsigned index)
{
  const auto h=Record<Elf64_Ehdr>(elf,0);
  return h.e_shoff+index*sizeof(Elf64_Shdr);
}

static unsigned FindSectionIndex(const Bytes &elf,const char *name)
{
  const auto h=Record<Elf64_Ehdr>(elf,0);
  const auto names=Record<Elf64_Shdr>(elf,h.e_shoff+h.e_shstrndx*sizeof(Elf64_Shdr));
  for (size_t i=1;i<h.e_shnum;i++) {
    const auto s=Record<Elf64_Shdr>(elf,h.e_shoff+i*sizeof(Elf64_Shdr));
    if (std::strcmp(reinterpret_cast<const char *>(elf.data()+names.sh_offset+s.sh_name),
                    name)==0)
      return i;
  }
  throw std::runtime_error("Missing test ELF section "+std::string(name));
}

static Elf64_Shdr FindSection(const Bytes &elf,const char *name)
{
  return Record<Elf64_Shdr>(elf,SectionOffset(elf,FindSectionIndex(elf,name)));
}

static size_t FindSymbolOffset(const Bytes &elf,const char *name)
{
  const auto table=FindSection(elf,".symtab");
  const auto strings=Record<Elf64_Shdr>(elf,SectionOffset(elf,table.sh_link));
  for (size_t at=0;at<table.sh_size;at+=sizeof(Elf64_Sym)) {
    const auto offset=table.sh_offset+at;
    const auto sym=Record<Elf64_Sym>(elf,offset);
    if (std::strcmp(reinterpret_cast<const char *>(elf.data()+strings.sh_offset+sym.st_name),
                    name)==0)
      return offset;
  }
  throw std::runtime_error("Missing test ELF symbol "+std::string(name));
}

static void VerifyExportNames(const Bytes &elf)
{
  const auto index=FindSectionIndex(elf,".kernel_exports");
  const auto metadata=FindSection(elf,".kernel_exports");
  size_t count=0;
  for (const auto *name:{"kernel_exports","kernel_native_exports"}) {
    const auto table=Record<Elf64_Sym>(elf,FindSymbolOffset(elf,name));
    if (table.st_shndx!=index || table.st_value<metadata.sh_addr ||
        table.st_size%16 || table.st_value-metadata.sh_addr>metadata.sh_size ||
        table.st_size>metadata.sh_size-(table.st_value-metadata.sh_addr))
      throw std::runtime_error("Invalid kernel export table extent");
    const auto offset=metadata.sh_offset+table.st_value-metadata.sh_addr;
    for (size_t i=0;i<table.st_size;i+=16) {
      const auto ptr=Record<uint64_t>(elf,offset+i);
      if (ptr<metadata.sh_addr || ptr-metadata.sh_addr>=metadata.sh_size)
        throw std::runtime_error("Kernel export name occupies the live payload");
      const auto at=metadata.sh_offset+ptr-metadata.sh_addr;
      const auto end=metadata.sh_offset+metadata.sh_size;
      if (!elf[at] || std::find(elf.begin()+at,elf.begin()+end,0)==elf.begin()+end)
        throw std::runtime_error("Invalid kernel export name in ELF metadata");
      count++;
    }
  }
  std::cout<<"Verified "<<count<<" export names reside in discarded ELF metadata\n";
}

static void VerifyTaskBodies(const Bytes &elf)
{
  const auto text=FindSectionIndex(elf,".text");
  const char *names[]{"JobQue","SpawnQue","Spawn","ExeCmdLineRetainedCpp"};
  const char *ends[]{"__job_que_end","__spawn_que_end","__spawn_end","__exe_cmd_line_end"};
  static_assert(std::size(names)==std::size(ends));
  uint64_t after=0;
  for (unsigned i=0;i<std::size(names);i++) {
    const auto body=Record<Elf64_Sym>(elf,FindSymbolOffset(elf,names[i]));
    const auto end=Record<Elf64_Sym>(elf,FindSymbolOffset(elf,ends[i]));
    if (body.st_shndx!=text || end.st_shndx!=text || body.st_value<after || !body.st_size ||
        body.st_value+body.st_size!=end.st_value)
      throw std::runtime_error("Wrong task function extent for "+std::string(names[i]));
    after=end.st_value;
  }
  std::cout<<"Verified the JobQue, SpawnQue, Spawn and ExeCmdLine caller ranges\n";
}

static uint64_t CompileStamp(const Bytes &elf)
{
  const auto header=Record<Elf64_Ehdr>(elf,0);
  auto section=[&](unsigned i) {
    return Record<Elf64_Shdr>(elf,header.e_shoff+i*sizeof(Elf64_Shdr));
  };
  for (unsigned i=1;i<header.e_shnum;i++) {
    const auto s=section(i);
    if (s.sh_type!=SHT_SYMTAB)
      continue;
    const auto strings=section(s.sh_link);
    for (size_t at=0;at<s.sh_size;at+=sizeof(Elf64_Sym)) {
      const auto sym=Record<Elf64_Sym>(elf,s.sh_offset+at);
      if (sym.st_shndx==SHN_ABS && std::strcmp(
          reinterpret_cast<const char *>(elf.data()+strings.sh_offset+sym.st_name),
          "__kernel_compile_time")==0)
        return sym.st_value;
    }
  }
  throw std::runtime_error("Missing seed kernel timestamp");
}

static void VerifyRejected(std::vector<CNativeLinkObject> objects,uint64_t stamp,
                           int64_t expected,const char *label="raw kernel input")
{
  size_t size=1;
  int64_t error=-1;
  auto *result=NativeKernelLinkCpp(objects.data(),objects.size(),stamp,&size,&error,nullptr);
  const bool okay=!result && !size && error==expected;
  NativeLinkFree(result);
  if (!okay)
    throw std::runtime_error(std::string(label)+": malformed raw kernel link result "+std::to_string(error)+
                             ", expected "+std::to_string(expected));
}

static void VerifyMalformed(const std::vector<CNativeLinkObject> &objects,
                            const Bytes &boot,uint64_t stamp)
{
  auto list=objects;
  list[1]=list[0];
  VerifyRejected(list,stamp,NL_SYMBOL);
  list=objects;
  auto bad=boot;
  auto verify=[&](int64_t expected) {
    list[0]={bad.data(),bad.size()};
    VerifyRejected(list,stamp,expected);
  };
  const auto rels=FindSection(bad,".rela.boot16");
  auto r=Record<Elf64_Rela>(boot,rels.sh_offset);
  r.r_info=ELF64_R_INFO(ELF64_R_SYM(r.r_info),R_X86_64_16);
  Store(bad,rels.sh_offset,r);
  verify(NL_RELOCATION);
  bad=boot;
  r=Record<Elf64_Rela>(boot,rels.sh_offset);
  r.r_info=ELF64_R_INFO(ELF64_R_SYM(r.r_info),R_X86_64_32);
  r.r_addend=INT64_MAX;
  Store(bad,rels.sh_offset,r);
  verify(NL_OVERFLOW);
  bad=boot;
  r=Record<Elf64_Rela>(boot,rels.sh_offset);
  r.r_offset=FindSection(bad,".boot16").sh_size;
  Store(bad,rels.sh_offset,r);
  verify(NL_RELOCATION);
  bad=boot;
  const auto symbols=FindSection(bad,".symtab");
  const auto r0=Record<Elf64_Rela>(boot,rels.sh_offset);
  auto sym=Record<Elf64_Sym>(bad,symbols.sh_offset+ELF64_R_SYM(r0.r_info)*sizeof(Elf64_Sym));
  sym.st_shndx=SHN_ABS;
  Store(bad,symbols.sh_offset+ELF64_R_SYM(r0.r_info)*sizeof(sym),sym);
  verify(NL_SYMBOL);
  bad=boot;
  const auto strings=FindSection(bad,".strtab");
  bad[strings.sh_offset+sym.st_name]='?';
  verify(NL_SYMBOL);
  bad=boot;
  const auto names=FindSection(bad,".shstrtab");
  bad[names.sh_offset+FindSection(bad,".boot16").sh_name+1]='x';
  verify(NL_SECTION);
}

static void VerifyFixedLayout(const std::vector<CNativeLinkObject> &objects,
                              const std::vector<Bytes> &inputs,
                              const std::vector<std::string> &paths,
                              const Bytes &linked,uint64_t stamp)
{
  auto index=[&](const char *name) {
    const auto path="T:/RawKernel/Kernel/"+std::string(name);
    const auto it=std::find(paths.begin(),paths.end(),path);
    if (it==paths.end())
      throw std::runtime_error("Missing raw kernel test input "+path);
    return size_t(it-paths.begin());
  };
  const auto exports=index("KLoadExports.o"),boot16=index("KStart16.asm.o"),
             boot32=index("KStart32.asm.o");
  auto list=objects;
  bool failed=false;
  auto reject=[&](size_t i,const Bytes &bad,int64_t error,const char *label) {
    list[i]={bad.data(),bad.size()};
    try {
      VerifyRejected(list,stamp,error,label);
    } catch (const std::exception &e) {
      std::cerr<<e.what()<<'\n';
      failed=true;
    }
    list[i]=objects[i];
  };

  // Extend the last metadata input so alignment between the export records
  // and names cannot absorb the byte that crosses the bootstrap boundary.
  auto bad=inputs[exports];
  const auto last=std::max(FindSectionIndex(bad,".kernel_exports"),
                           FindSectionIndex(bad,".kernel_export_names"));
  const auto at=SectionOffset(bad,last);
  auto section=Record<Elf64_Shdr>(bad,at);
  const auto placed=FindSection(linked,".kernel_exports");
  const auto padding=SYS_FIXED_AREA+1-placed.sh_addr-placed.sh_size;
  const auto offset=(bad.size()+section.sh_addralign-1)&~(section.sh_addralign-1);
  bad.resize(offset);
  bad.insert(bad.end(),inputs[exports].begin()+section.sh_offset,
             inputs[exports].begin()+section.sh_offset+section.sh_size);
  section.sh_offset=offset;
  section.sh_size+=padding;
  bad.resize(offset+section.sh_size);
  Store(bad,at,section);
  reject(exports,bad,NL_OVERFLOW,"Export metadata overlaps fixed bootstrap area");

  auto move=[&](size_t i,const char *name,const char *section_name,uint64_t value,
                const char *label) {
    auto object=inputs[i];
    const auto at=FindSymbolOffset(object,name);
    auto sym=Record<Elf64_Sym>(object,at);
    sym.st_shndx=FindSectionIndex(object,section_name);
    sym.st_value=value;
    Store(object,at,sym);
    reject(i,object,NL_SYMBOL,label);
  };
  move(boot32,"CORE0_32BIT_INIT",".data",0,"32-bit entry in data");
  move(boot32,"CORE0_32BIT_INIT",".boot32",
       FindSection(inputs[boot32],".boot32").sh_size,"32-bit entry past code");
  move(boot16,"SYS_RUN_LEVEL",".boot16",
       FindSection(inputs[boot16],".boot16").sh_size-1,"Run-level field crosses section end");

  // The original configuration data is read by packed kernel code. Moving
  // it into .kernel_exports leaves those relocations targeting ELF metadata
  // that the packer will replace with its generated patch table.
  for (const auto *metadata_name:{".kernel_exports",".kernel_export_names"}) {
    bad=inputs[boot32];
    const auto h=Record<Elf64_Ehdr>(bad,0);
    const auto names_at=SectionOffset(bad,h.e_shstrndx);
    auto names=Record<Elf64_Shdr>(bad,names_at);
    const auto ro_at=SectionOffset(bad,FindSectionIndex(bad,".rodata"));
    auto ro=Record<Elf64_Shdr>(bad,ro_at);
    const auto old_names=names.sh_offset;
    names.sh_offset=bad.size();
    bad.insert(bad.end(),inputs[boot32].begin()+old_names,
               inputs[boot32].begin()+old_names+names.sh_size);
    const auto length=std::strlen(metadata_name)+1;
    ro.sh_name=names.sh_size;
    bad.insert(bad.end(),metadata_name,metadata_name+length);
    names.sh_size+=length;
    Store(bad,names_at,names);
    Store(bad,ro_at,ro);
    reject(boot32,bad,NL_RELOCATION,"Packed code references discarded metadata");
  }
  if (failed)
    throw std::runtime_error("Fixed kernel layout validation failed");
}

// Append a read-only test object. Its address slots live at the end of
// the discarded export metadata, so the kernel entry code stays intact.
struct CTestStrings
{
  Elf64_Ehdr header{};
  Elf64_Shdr sections[6]{};
  Elf64_Sym symbols[2]{};
  Elf64_Rela rels[6]{};
  char names[96]="\0.strtab\0.symtab\0.rodata.str1.1\0.kernel_export_names\0.rela.kernel_export_names";
  char literals[24]="-me\0repeat-me\0repeat-me";
  uint8_t slots[28]{};

  CTestStrings()
  {
    std::memcpy(header.e_ident,ELFMAG,SELFMAG);
    header.e_ident[EI_CLASS]=ELFCLASS64;
    header.e_ident[EI_DATA]=ELFDATA2LSB;
    header.e_ident[EI_VERSION]=header.e_version=EV_CURRENT;
    header.e_type=ET_REL;
    header.e_machine=EM_X86_64;
    header.e_ehsize=sizeof(header);
    header.e_shoff=offsetof(CTestStrings,sections);
    header.e_shentsize=sizeof(Elf64_Shdr);
    header.e_shnum=std::size(sections);
    header.e_shstrndx=1;
    unsigned name=1;
    for (unsigned i=1;i<header.e_shnum;i++) {
      sections[i].sh_name=name;
      name+=std::strlen(names+name)+1;
    }
    auto section=[&](unsigned i,unsigned type,size_t offset,size_t size,unsigned align) {
      auto &s=sections[i];
      s.sh_type=type;
      s.sh_offset=offset;
      s.sh_size=size;
      s.sh_addralign=align;
    };
    section(1,SHT_STRTAB,offsetof(CTestStrings,names),sizeof(names),1);
    section(2,SHT_SYMTAB,offsetof(CTestStrings,symbols),sizeof(symbols),8);
    sections[2].sh_link=1;
    sections[2].sh_info=2;
    sections[2].sh_entsize=sizeof(Elf64_Sym);
    symbols[1].st_shndx=3;
    symbols[1].st_info=ELF64_ST_INFO(STB_LOCAL,STT_SECTION);
    section(3,SHT_PROGBITS,offsetof(CTestStrings,literals),sizeof(literals),1);
    sections[3].sh_flags=SHF_ALLOC|SHF_MERGE|SHF_STRINGS;
    sections[3].sh_entsize=1;
    section(4,SHT_PROGBITS,offsetof(CTestStrings,slots),sizeof(slots),1);
    sections[4].sh_flags=SHF_ALLOC;
    section(5,SHT_RELA,offsetof(CTestStrings,rels),sizeof(rels),8);
    sections[5].sh_link=2;
    sections[5].sh_info=4;
    sections[5].sh_entsize=sizeof(Elf64_Rela);
    rels[0]={0,ELF64_R_INFO(1,R_X86_64_64),4};
    rels[1]={8,ELF64_R_INFO(1,R_X86_64_32),14};
    rels[2]={12,ELF64_R_INFO(1,R_X86_64_32S),17};
    rels[3]={16,ELF64_R_INFO(1,R_X86_64_32),23};
    rels[4]={20,ELF64_R_INFO(1,R_X86_64_32),0};
    rels[5]={24,ELF64_R_INFO(1,R_X86_64_32),3};
  }
};

static void VerifyStrings(std::vector<CNativeLinkObject> objects,uint64_t stamp)
{
  CTestStrings literals;
  objects.push_back({reinterpret_cast<const uint8_t *>(&literals),sizeof(literals)});
  auto verify=[&](bool merge) {
    size_t size=0;
    int64_t error=-1;
    std::unique_ptr<uint8_t,decltype(&NativeLinkFree)> image(
        NativeKernelLinkCpp(objects.data(),objects.size(),stamp,&size,&error,nullptr),
        NativeLinkFree);
    if (!image || error!=NL_OK)
      throw std::runtime_error("Cannot link string test object: "+std::to_string(error));
    const Bytes elf(image.get(),image.get()+size);
    const auto meta=FindSection(elf,".kernel_exports"),ro=FindSection(elf,".rodata");
    const auto at=meta.sh_offset+meta.sh_size-sizeof(literals.slots);
    const auto first=Record<uint64_t>(elf,at);
    const auto second=Record<uint32_t>(elf,at+8);
    if (first<ro.sh_addr || first>ro.sh_addr+ro.sh_size-10 ||
        uint64_t(second)+10>ro.sh_addr+ro.sh_size ||
        second!=first+(merge?0:10) || Record<uint32_t>(elf,at+12)!=second+3 ||
        Record<uint32_t>(elf,at+16)!=second+9 ||
        Record<uint32_t>(elf,at+20)!=(merge?first+6:first-4) ||
        Record<uint32_t>(elf,at+24)!=(merge?first+9:first-1) ||
        std::memcmp(elf.data()+ro.sh_offset+(first-ro.sh_addr),"repeat-me",10))
      throw std::runtime_error("Kernel string relocation mismatch");
  };
  verify(true);
  literals.sections[3].sh_flags=SHF_ALLOC;
  verify(false);
  literals.sections[3].sh_flags=SHF_ALLOC|SHF_MERGE|SHF_STRINGS;
  literals.sections[3].sh_addralign=8;
  verify(false);
  literals.sections[3].sh_addralign=1;
  literals.symbols[1].st_info=ELF64_ST_INFO(STB_LOCAL,STT_OBJECT);
  verify(false);
  literals.symbols[1].st_info=ELF64_ST_INFO(STB_LOCAL,STT_SECTION);
  literals.literals[23]='!';
  verify(false);
  std::cout<<"Verified kernel string sharing, suffixes, interior offsets and unmerged sections\n";
}

struct CTestExport
{
  std::string name;
  uint8_t type;
  uint32_t value;
};

static std::vector<CTestExport> Exports(const Bytes &image)
{
  const auto header=Record<CBinFile>(image,0);
  std::vector<CTestExport> result;
  size_t at=header.patch_table_offset;
  while (at<image.size() && image[at]!=IET_END) {
    const auto type=image[at++];
    if (type!=IET_REL32_EXPORT && type!=IET_IMM32_EXPORT)
      throw std::runtime_error("Unexpected kernel patch record");
    const auto value=Record<uint32_t>(image,at);
    at+=4;
    const auto end=std::find(image.begin()+at,image.end(),0);
    if (end==image.end() || end==image.begin()+at ||
        (type==IET_REL32_EXPORT && value>header.patch_table_offset-BIN_HEADER_SIZE))
      throw std::runtime_error("Invalid kernel export record");
    result.push_back({std::string(image.begin()+at,end),type,value});
    at=end-image.begin()+1;
  }
  if (at==image.size() || result.empty())
    throw std::runtime_error("Missing kernel export terminator");
  return result;
}

static void VerifyExports(const Bytes &seed,const Bytes &rebuilt)
{
  const auto a=Exports(seed),b=Exports(rebuilt);
  if (a.size()!=b.size())
    throw std::runtime_error("Static link changed the export count");
  for (size_t i=0;i<a.size();i++)
    if (a[i].name!=b[i].name || a[i].type!=b[i].type ||
        (a[i].type==IET_IMM32_EXPORT && a[i].value!=b[i].value))
      throw std::runtime_error("Static link changed export "+a[i].name);
  std::cout<<"Verified "<<a.size()<<" exports against the host-linked kernel\n";
}

int main(int argc,char **argv)
{
  if (argc<8)
    return 2;
  try {
    namespace fs=std::filesystem;
    const auto root=fs::absolute(argv[1]).lexically_normal();
    const auto seed=FileRead(argv[2]);
    const auto stamp=CompileStamp(seed);
    std::vector<Bytes> inputs;
    std::vector<std::string> paths;
    for (int i=6;i<argc;i++) {
      const auto relative=fs::absolute(argv[i]).lexically_normal().lexically_relative(root);
      const auto name=relative.generic_string();
      if (relative.empty() || relative.is_absolute() || name.starts_with("../") ||
          name.find_first_of("\"\\\n\r")!=std::string::npos)
        throw std::runtime_error("Invalid raw kernel object path");
      paths.push_back("T:/RawKernel/"+name);
      inputs.push_back(FileRead(argv[i]));
    }
    std::vector<CNativeLinkObject> objects;
    for (const auto &input:inputs)
      objects.push_back({input.data(),input.size()});
    size_t size=0;
    int64_t error=-1;
    using Image=std::unique_ptr<uint8_t,decltype(&NativeLinkFree)>;
    Image elf(NativeKernelLinkCpp(objects.data(),objects.size(),stamp,&size,
                                  &error,nullptr),NativeLinkFree);
    if (!elf || error!=NL_OK)
      throw std::runtime_error("Raw kernel static link failed: "+std::to_string(error));
    size_t image_size=0;
    Image image(NativeKernelImageCpp(elf.get(),size,&image_size,&error,nullptr),NativeLinkFree);
    if (!image || error!=NL_OK)
      throw std::runtime_error("Raw kernel packing failed: "+std::to_string(error));
    size_t repeat_size=0;
    Image repeat(NativeKernelLinkCpp(objects.data(),objects.size(),stamp,&repeat_size,
                                     &error,nullptr),NativeLinkFree);
    if (!repeat || error!=NL_OK || size!=repeat_size || std::memcmp(elf.get(),repeat.get(),size))
      throw std::runtime_error("Raw kernel link is not deterministic");
    size_t seed_size=0;
    Image seed_image(NativeKernelImageCpp(seed.data(),seed.size(),&seed_size,&error,nullptr),
                     NativeLinkFree);
    if (!seed_image || error!=NL_OK)
      throw std::runtime_error("Cannot pack the host-linked seed kernel");
    VerifyExportNames(seed);
    const Bytes linked(elf.get(),elf.get()+size);
    VerifyExportNames(linked);
    VerifyTaskBodies(seed);
    VerifyTaskBodies(linked);
    VerifyExports(Bytes(seed_image.get(),seed_image.get()+seed_size),
                  Bytes(image.get(),image.get()+image_size));
    VerifyMalformed(objects,inputs.front(),stamp);
    VerifyFixedLayout(objects,inputs,paths,linked,stamp);
    VerifyStrings(objects,stamp);
    std::ofstream output(argv[3],std::ios::binary);
    output.write(reinterpret_cast<const char *>(elf.get()),size);
    std::ofstream packed(argv[4],std::ios::binary);
    packed.write(reinterpret_cast<const char *>(image.get()),image_size);
    std::ofstream list(argv[5],std::ios::binary);
    list<<"#define RAW_KERNEL_COUNT "<<paths.size()
        <<"\n#define RAW_KERNEL_STAMP 0x"<<std::hex<<stamp<<std::dec
        <<"\nU0 RawKernelPaths(U8 **paths)\n{\n";
    for (size_t i=0;i<paths.size();i++)
      list<<"  paths["<<i<<"]=\""<<paths[i]<<"\";\n";
    list<<"}\n";
    if (!output || !packed || !list)
      throw std::runtime_error("Cannot write raw kernel link evidence");
    std::cout<<"Statically linked "<<objects.size()<<" raw kernel objects: "
             <<size<<" ELF bytes, "<<image_size<<" packed bytes; 13 malformed links rejected\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
