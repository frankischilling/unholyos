#include "../Compiler/Native/NativeLink.UHPP"
#include "../Kernel/KernelA.UHPP"
#include "BootMedia.hpp"

#include <cstring>
#include <cstdlib>
#include <elf.h>
#include <iostream>

extern "C" uint8_t *NativeLinkAlloc(size_t size,void *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" void NativeLinkFree(void *ptr)
{
  std::free(ptr);
}

static void Check(bool okay,const char *what)
{
  if (!okay) throw std::runtime_error(what);
}

template<class T> static T Read(const Bytes &bytes,size_t offset)
{
  Check(offset<=bytes.size() && sizeof(T)<=bytes.size()-offset,"Bad fixture extent");
  T value;
  std::memcpy(&value,bytes.data()+offset,sizeof(value));
  return value;
}

template<class T> static void Write(Bytes &bytes,size_t offset,const T &value)
{
  Check(offset<=bytes.size() && sizeof(T)<=bytes.size()-offset,"Bad mutation extent");
  std::memcpy(bytes.data()+offset,&value,sizeof(value));
}

static size_t SectionOffset(const Bytes &bytes,size_t index)
{
  const auto h=Read<Elf64_Ehdr>(bytes,0);
  Check(index<h.e_shnum,"Bad fixture section index");
  return h.e_shoff+index*sizeof(Elf64_Shdr);
}

static Elf64_Shdr Section(const Bytes &bytes,size_t index)
{
  return Read<Elf64_Shdr>(bytes,SectionOffset(bytes,index));
}

static size_t FindGroup(const Bytes &bytes)
{
  const auto h=Read<Elf64_Ehdr>(bytes,0);
  for (size_t i=1;i<h.e_shnum;i++) {
    const auto sh=Section(bytes,i);
    if (sh.sh_type==SHT_GROUP && sh.sh_size>=12) return i;
  }
  throw std::runtime_error("Fixture has no multi-member COMDAT group");
}

static Bytes Link(const std::vector<const Bytes *> &inputs,const Bytes &bindings,
                  CNativeLinkError expected)
{
  std::vector<CNativeLinkObject> objects;
  for (const auto *input:inputs) objects.push_back({input->data(),input->size()});
  size_t size=1;
  int64_t error=-1;
  auto *body=NativeLinkObjectsCpp(objects.data(),objects.size(),
      reinterpret_cast<const char *>(bindings.data()),bindings.size(),&size,&error,nullptr);
  Bytes result;
  if (body) result.assign(body,body+size);
  NativeLinkFree(body);
  if (error!=expected || (expected==NL_OK?result.empty():size || !result.empty()))
    throw std::runtime_error("COMDAT link status "+std::to_string(error)+
                             ", expected "+std::to_string(expected));
  return result;
}

static Bytes WithoutGroups(Bytes bytes)
{
  const auto h=Read<Elf64_Ehdr>(bytes,0);
  for (size_t i=1;i<h.e_shnum;i++) {
    auto sh=Section(bytes,i);
    sh.sh_flags&=~uint64_t(SHF_GROUP);
    if (sh.sh_type==SHT_GROUP) {
      sh.sh_type=SHT_PROGBITS;
      sh.sh_link=sh.sh_info=0;
    }
    Write(bytes,SectionOffset(bytes,i),sh);
  }
  return bytes;
}

int main(int argc,char **argv)
{
  if (argc!=6) {
    std::cerr<<"Usage: TestNativeComdat entry.o consumer.o first.o second.o bindings\n";
    return 2;
  }
  try {
    const auto entry=FileRead(argv[1]),consumer=FileRead(argv[2]),
               first=FileRead(argv[3]),second=FileRead(argv[4]),bindings=FileRead(argv[5]);
    const size_t group_index=FindGroup(second);
    FindGroup(first);
    const auto group=Section(second,group_index);
    const auto member=Read<uint32_t>(second,group.sh_offset+4);
    const auto member2=Read<uint32_t>(second,group.sh_offset+8);
    const auto a=Link({&entry,&consumer,&first,&second},bindings,NL_OK);
    const auto b=Link({&entry,&consumer,&second,&first},bindings,NL_OK);
    Check(a!=b,"Reversed group order did not change output");
    Check(a==Link({&entry,&consumer,&first,&second},bindings,NL_OK),"Nondeterministic COMDAT image");
    const auto plain_first=WithoutGroups(first),plain_second=WithoutGroups(second);
    const auto plain=Link({&entry,&consumer,&plain_first,&plain_second},bindings,NL_OK);
    Check(Read<CBinFile>(a,0).patch_table_offset<Read<CBinFile>(plain,0).patch_table_offset,
          "Discarded COMDAT sections still occupy payload");
    auto Reject=[&](const Bytes &bad,CNativeLinkError expected=NL_SECTION) {
      // Validate losing groups too; selection cannot hide malformed input.
      Link({&entry,&consumer,&first,&bad},bindings,expected);
    };
    auto ChangeGroup=[&](auto change) {
      auto bad=second;
      auto sh=group;
      change(sh);
      Write(bad,SectionOffset(bad,group_index),sh);
      Reject(bad);
    };
    ChangeGroup([](auto &sh) { sh.sh_info=0; });
    ChangeGroup([](auto &sh) { sh.sh_link=0; });
    ChangeGroup([](auto &sh) { sh.sh_entsize=8; });
    ChangeGroup([](auto &sh) { sh.sh_size=4; });
    ChangeGroup([](auto &sh) { sh.sh_flags=SHF_ALLOC; });
    auto bad=second;
    Write(bad,group.sh_offset,uint32_t{2});
    Reject(bad);
    bad=second;
    Write(bad,group.sh_offset+4,uint32_t{0});
    Reject(bad);
    bad=second;
    Write(bad,group.sh_offset+4,uint32_t{UINT32_MAX});
    Reject(bad);
    bad=second;
    Write(bad,group.sh_offset+8,member);
    Reject(bad);
    bad=second;
    auto sh=Section(bad,member);
    sh.sh_flags&=~uint64_t(SHF_GROUP);
    Write(bad,SectionOffset(bad,member),sh);
    Reject(bad);
    bad=second;
    sh=Section(bad,member2);
    Check(sh.sh_type==SHT_RELA && sh.sh_info==member,"Expected grouped RELA member");
    sh.sh_info=1;
    Write(bad,SectionOffset(bad,member2),sh);
    Reject(bad);
    bad=second;
    sh=Section(bad,member2);
    auto rel=Read<Elf64_Rela>(bad,sh.sh_offset);
    rel.r_info=ELF64_R_INFO(UINT32_MAX,ELF64_R_TYPE(rel.r_info));
    Write(bad,sh.sh_offset,rel);
    Reject(bad,NL_RELOCATION);
    Link({&first},bindings,NL_SECTION);
    std::cout<<"COMDAT selection, payload removal, order, determinism and 13 rejection cases passed\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
