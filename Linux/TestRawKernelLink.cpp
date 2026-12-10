#include "../Compiler/NativeLink.hpp"
#include "../Compiler/NativeKernelImage.hpp"
#include "../Kernel/KernelA.hpp"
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

static Elf64_Shdr FindSection(const Bytes &elf,const char *name)
{
  const auto h=Record<Elf64_Ehdr>(elf,0);
  const auto names=Record<Elf64_Shdr>(elf,h.e_shoff+h.e_shstrndx*sizeof(Elf64_Shdr));
  for (size_t i=1;i<h.e_shnum;i++) {
    const auto s=Record<Elf64_Shdr>(elf,h.e_shoff+i*sizeof(Elf64_Shdr));
    if (std::strcmp(reinterpret_cast<const char *>(elf.data()+names.sh_offset+s.sh_name),
                    name)==0)
      return s;
  }
  throw std::runtime_error("Missing test ELF section "+std::string(name));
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
                           int64_t expected)
{
  size_t size=1;
  int64_t error=-1;
  auto *result=NativeKernelLinkCpp(objects.data(),objects.size(),stamp,&size,&error,nullptr);
  const bool okay=!result && !size && error==expected;
  NativeLinkFree(result);
  if (!okay)
    throw std::runtime_error("Malformed raw kernel link result "+std::to_string(error)+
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
    VerifyExports(Bytes(seed_image.get(),seed_image.get()+seed_size),
                  Bytes(image.get(),image.get()+image_size));
    VerifyMalformed(objects,inputs.front(),stamp);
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
             <<size<<" ELF bytes, "<<image_size<<" packed bytes; 7 malformed links rejected\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
