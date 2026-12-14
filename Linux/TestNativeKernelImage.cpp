#include "../Compiler/Native/NativeKernelImage.UHPP"
#include "../Kernel/KernelA.UHPP"
#include "BootMedia.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <elf.h>
#include <iostream>

static void Check(bool okay,const std::string &message)
{
  if (!okay)
    throw std::runtime_error(message);
}

extern "C" uint8_t *KernelImageAlloc(size_t size,void *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" void KernelImageFree(void *ptr)
{
  std::free(ptr);
}

template<class T>
static T Record(const Bytes &bytes,size_t offset)
{
  Check(offset<=bytes.size() && sizeof(T)<=bytes.size()-offset,
        "Kernel ELF test record out of bounds");
  T result;
  std::memcpy(&result,bytes.data()+offset,sizeof(result));
  return result;
}

template<class T>
static void Store(Bytes &bytes,size_t offset,const T &record)
{
  Check(offset<=bytes.size() && sizeof(T)<=bytes.size()-offset,
        "Kernel ELF test mutation out of bounds");
  std::memcpy(bytes.data()+offset,&record,sizeof(record));
}

static size_t SectionOffset(const Elf64_Ehdr &header,unsigned i)
{
  return header.e_shoff+uint64_t(i)*sizeof(Elf64_Shdr);
}

static void Verify(const Bytes &elf,const Bytes *expected,int64_t error)
{
  size_t size=1;
  int64_t actual=-1;
  auto *image=NativeKernelImageCpp(elf.data(),elf.size(),&size,&actual,nullptr);
  const bool okay=expected ? image && actual==NL_OK && size==expected->size() &&
      std::equal(expected->begin(),expected->end(),image) :
      !image && actual==error && !size;
  KernelImageFree(image);
  Check(okay,"Native kernel image result differs: status "+std::to_string(actual));
}

int main(int argc,char **argv)
{
  if (argc!=3) {
    std::cerr<<"Usage: TestNativeKernelImage kernel.elf kernel.BIN.C\n";
    return 2;
  }
  try {
    const auto elf=FileRead(argv[1]),expected=FileRead(argv[2]);
    Verify(elf,&expected,NL_OK);
    const auto h=Record<Elf64_Ehdr>(elf,0);
    const auto names=Record<Elf64_Shdr>(elf,SectionOffset(h,h.e_shstrndx));
    unsigned sym_index=0,export_index=0,boot_index=0;
    for (unsigned i=1;i<h.e_shnum;i++) {
      const auto sh=Record<Elf64_Shdr>(elf,SectionOffset(h,i));
      const auto *name=reinterpret_cast<const char *>(elf.data()+names.sh_offset+sh.sh_name);
      if (sh.sh_type==SHT_SYMTAB) sym_index=i;
      if (std::strcmp(name,".kernel_exports")==0) export_index=i;
      if (std::strcmp(name,".boot16")==0) boot_index=i;
    }
    Check(sym_index && export_index && boot_index,"Missing linked kernel test sections");
    auto bad=elf;
    bad.resize(63);
    Verify(bad,nullptr,NL_HEADER);
    bad=elf;
    auto header=h;
    header.e_type=ET_REL;
    Store(bad,0,header);
    Verify(bad,nullptr,NL_HEADER);
    bad=elf;
    header=h;
    header.e_shoff=bad.size();
    Store(bad,0,header);
    Verify(bad,nullptr,NL_HEADER);
    bad=elf;
    auto offset=SectionOffset(h,boot_index);
    auto boot=Record<Elf64_Shdr>(bad,offset);
    auto section=boot;
    section.sh_size=bad.size();
    Store(bad,offset,section);
    Verify(bad,nullptr,NL_SECTION);
    bad=elf;
    section=boot;
    section.sh_flags|=SHF_TLS;
    Store(bad,offset,section);
    Verify(bad,nullptr,NL_SECTION);
    bad=elf;
    bad[boot.sh_offset+offsetof(CBinFile,bin_signature)]^=1;
    Verify(bad,nullptr,NL_HEADER);
    bad=elf;
    offset=SectionOffset(h,sym_index);
    auto symtab=Record<Elf64_Shdr>(bad,offset);
    section=symtab;
    section.sh_link=h.e_shnum;
    Store(bad,offset,section);
    Verify(bad,nullptr,NL_SYMBOL);
    const auto strings=Record<Elf64_Shdr>(elf,SectionOffset(h,symtab.sh_link));
    size_t table_symbol=0;
    for (size_t at=symtab.sh_offset;at<symtab.sh_offset+symtab.sh_size;
         at+=sizeof(Elf64_Sym)) {
      const auto s=Record<Elf64_Sym>(elf,at);
      const auto *name=reinterpret_cast<const char *>(elf.data()+strings.sh_offset+s.st_name);
      if (std::strcmp(name,"kernel_exports")==0) table_symbol=at;
    }
    Check(table_symbol,"Missing kernel export table symbol");
    const auto table=Record<Elf64_Sym>(elf,table_symbol);
    const auto table_section=Record<Elf64_Shdr>(elf,SectionOffset(h,table.st_shndx));
    const auto table_offset=table_section.sh_offset+table.st_value-table_section.sh_addr;
    bad=elf;
    auto symbol=table;
    symbol.st_size=15;
    Store(bad,table_symbol,symbol);
    Verify(bad,nullptr,NL_SYMBOL);
    bad=elf;
    Store<uint64_t>(bad,table_offset,UINT64_MAX);
    Verify(bad,nullptr,NL_SYMBOL);
    bad=elf;
    Store<uint64_t>(bad,table_offset+8,UINT64_MAX);
    Verify(bad,nullptr,NL_OVERFLOW);
    std::cout<<"Native kernel image matches host bytes; 10 malformed ELF cases rejected\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
