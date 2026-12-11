#include "NativeKernelImage.hpp"
#include "../../Kernel/KernelA.hpp"

extern "C" uint8_t *KernelImageAlloc(size_t size,void *heap);
extern "C" void KernelImageFree(void *ptr);

namespace {
struct CElfHeader
{
  uint8_t ident[16];
  uint16_t type,machine;
  uint32_t version;
  uint64_t entry,phoff,shoff;
  uint32_t flags;
  uint16_t ehsize,phentsize,phnum,shentsize,shnum,shstrndx;
};

struct CElfSection
{
  uint32_t name,type;
  uint64_t flags,addr,offset,size;
  uint32_t link,info;
  uint64_t align,entsize;
};

struct CElfSymbol
{
  uint32_t name;
  uint8_t info,other;
  uint16_t section;
  uint64_t value,size;
};

static_assert(sizeof(CElfHeader)==64 && sizeof(CElfSection)==64 &&
              sizeof(CElfSymbol)==24);

constexpr uint64_t KI_LIMIT=uint64_t{1}<<31;
constexpr uint64_t KI_ALLOC=2;
constexpr uint32_t KI_PROGBITS=1,KI_SYMTAB=2,KI_STRTAB=3,KI_NOBITS=8;
constexpr const char *KI_PREFIX="__unholyos_sysv.";

bool Range(uint64_t start,uint64_t count,uint64_t limit)
{
  return start<=limit && count<=limit-start;
}

void Copy(void *dst,const void *src,size_t size)
{
  auto *d=static_cast<uint8_t *>(dst);
  auto *s=static_cast<const uint8_t *>(src);
  for (size_t i=0;i<size;i++)
    d[i]=s[i];
}

template<class T>
T Record(const uint8_t *src)
{
  T value;
  Copy(&value,src,sizeof(value));
  return value;
}

uint64_t Read(const uint8_t *src,unsigned width)
{
  uint64_t value=0;
  for (unsigned i=0;i<width;i++)
    value|=uint64_t(src[i])<<(i*8);
  return value;
}

void Write(uint8_t *dst,uint64_t value,unsigned width)
{
  for (unsigned i=0;i<width;i++,value>>=8)
    dst[i]=value;
}

bool Equal(const char *a,const char *b)
{
  while (*a && *a==*b) { a++; b++; }
  return *a==*b;
}

bool Prefix(const char *a,const char *b)
{
  while (*b)
    if (*a++!=*b++)
      return false;
  return true;
}

size_t Length(const char *p)
{
  size_t n=0;
  while (p[n]) n++;
  return n;
}

struct CKernelImage
{
  const uint8_t *elf;
  size_t size;
  CElfHeader header;
  CElfSection names,symtab,strings;
  uint64_t base=0,limit=0,patch=0;
  CElfSymbol public_exports,native_exports;
  bool have_native=false;

  CElfSection Section(unsigned i) const
  {
    return Record<CElfSection>(elf+header.shoff+uint64_t(i)*sizeof(CElfSection));
  }

  const char *String(const CElfSection &table,uint64_t offset) const
  {
    if (offset>=table.size)
      return nullptr;
    const auto *p=reinterpret_cast<const char *>(elf+table.offset+offset);
    for (uint64_t i=0;i<table.size-offset;i++)
      if (!p[i]) return p;
    return nullptr;
  }

  const char *AddressString(uint64_t address) const
  {
    for (unsigned i=1;i<header.shnum;i++) {
      const auto s=Section(i);
      if ((s.flags&KI_ALLOC) && s.type==KI_PROGBITS &&
          address>=s.addr && address-s.addr<s.size)
        return String(s,address-s.addr);
    }
    return nullptr;
  }

  CNativeLinkError Sections()
  {
    if (!elf || size<sizeof(header) || size>=KI_LIMIT)
      return NL_HEADER;
    header=Record<CElfHeader>(elf);
    constexpr uint8_t magic[]{0x7f,'E','L','F',2,1,1};
    for (unsigned i=0;i<sizeof(magic);i++)
      if (header.ident[i]!=magic[i]) return NL_HEADER;
    if (header.type!=2 || header.machine!=62 || header.version!=1 ||
        header.flags || header.ehsize!=sizeof(header) ||
        header.shentsize!=sizeof(CElfSection) || !header.shnum ||
        header.shnum>=0xff00 || !header.shstrndx ||
        header.shstrndx>=header.shnum || header.shoff<sizeof(header) ||
        !Range(header.shoff,uint64_t(header.shnum)*sizeof(CElfSection),size))
      return NL_HEADER;
    const auto *zero=elf+header.shoff;
    for (unsigned i=0;i<sizeof(CElfSection);i++)
      if (zero[i]) return NL_SECTION;
    names=Section(header.shstrndx);
    if (names.type!=KI_STRTAB || !names.size || !Range(names.offset,names.size,size))
      return NL_SECTION;
    unsigned tables=0;
    for (unsigned i=1;i<header.shnum;i++) {
      const auto s=Section(i);
      const auto *name=String(names,s.name);
      if (!name || (s.type!=KI_NOBITS && !Range(s.offset,s.size,size)) ||
          (s.align && (s.align&(s.align-1))) ||
          (s.flags&(0x200|0x400)) || s.type==14 || s.type==15 ||
          s.type==16 || s.type==17 || s.type==18 || s.type==11)
        return NL_SECTION;
      if (s.flags&KI_ALLOC) {
        if ((s.flags&~uint64_t{0x37}) ||
            (s.type!=KI_PROGBITS && s.type!=KI_NOBITS) ||
            Equal(name,".init") || Equal(name,".fini") ||
            Prefix(name,".ctors") || Prefix(name,".dtors") ||
            Prefix(name,".eh_frame") || Prefix(name,".gcc_except_table") ||
            ((s.flags&32) && !(s.flags&16)) ||
            ((s.flags&16) && (!s.entsize || s.size%s.entsize)) ||
            (s.type==KI_NOBITS && (s.flags&(4|16))))
          return NL_SECTION;
      }
      if (s.type==KI_SYMTAB) {
        symtab=s;
        tables++;
      }
    }
    if (tables!=1 || symtab.entsize!=sizeof(CElfSymbol) ||
        !symtab.size || symtab.size%sizeof(CElfSymbol) ||
        symtab.link>=header.shnum)
      return NL_SYMBOL;
    strings=Section(symtab.link);
    if (strings.type!=KI_STRTAB || !strings.size ||
        !symtab.info || symtab.info>symtab.size/sizeof(CElfSymbol))
      return NL_SYMBOL;
    return NL_OK;
  }

  CNativeLinkError Symbols()
  {
    unsigned found=0;
    const uint64_t count=symtab.size/sizeof(CElfSymbol);
    for (uint64_t i=0;i<count;i++) {
      const auto s=Record<CElfSymbol>(elf+symtab.offset+i*sizeof(CElfSymbol));
      const auto *name=String(strings,s.name);
      const unsigned type=s.info&15,bind=s.info>>4;
      if (!name || type>4 || (bind>2 && bind!=10) || (s.other&~3U) ||
          (i<symtab.info)!=(bind==0))
        return NL_SYMBOL;
      if (!s.section) {
        if (s.value || s.size) return NL_SYMBOL;
      } else if (s.section!=0xfff1) {
        if (s.section>=header.shnum) return NL_SYMBOL;
        const auto sh=Section(s.section);
        if (s.value<sh.addr || !Range(s.value-sh.addr,s.size,sh.size))
          return NL_SYMBOL;
      }
      unsigned bit=0;
      if (Equal(name,"SYS_KERNEL")) { base=s.value; bit=1; }
      else if (Equal(name,"__kernel_image_limit")) { limit=s.value; bit=2; }
      else if (Equal(name,"__patch_table_offset")) { patch=s.value; bit=4; }
      else if (Equal(name,"kernel_exports")) { public_exports=s; bit=8; }
      else if (Equal(name,"kernel_native_exports")) {
        native_exports=s; have_native=true; bit=16;
      }
      if (bit && (found&bit)) return NL_SYMBOL;
      found|=bit;
    }
    if ((found&15)!=15 || base<BIN_HEADER_SIZE || limit<=base ||
        limit>=KI_LIMIT || header.entry!=base || patch<BIN_HEADER_SIZE ||
        patch>=limit-(base-BIN_HEADER_SIZE))
      return NL_SYMBOL;
    return NL_OK;
  }

  CNativeLinkError SectionsToImage(uint8_t *image) const
  {
    const auto start=base-BIN_HEADER_SIZE;
    uint64_t end=start;
    bool metadata=false;
    for (unsigned i=1;i<header.shnum;i++) {
      const auto s=Section(i);
      if (!(s.flags&KI_ALLOC) || s.type!=KI_PROGBITS || !s.size)
        continue;
      if (Equal(String(names,s.name),".kernel_exports")) {
        if (metadata || s.addr!=start+patch)
          return NL_SECTION;
        metadata=true;
        continue;
      }
      if (s.addr<end || !Range(s.addr-start,s.size,patch))
        return NL_SECTION;
      Copy(image+s.addr-start,elf+s.offset,s.size);
      end=s.addr+s.size;
    }
    return metadata &&
        Read(image+offsetof(CBinFile,bin_signature),4)==BIN_SIGNATURE_VAL &&
        Read(image+offsetof(CBinFile,org),8)==base &&
        Read(image+offsetof(CBinFile,patch_table_offset),8)==patch ? NL_OK:NL_HEADER;
  }

  CNativeLinkError Exports(const CElfSymbol &table,const char *prefix,
                           uint8_t *image,uint64_t &at) const
  {
    const auto capacity=limit-(base-BIN_HEADER_SIZE);
    if (!table.section || table.section>=header.shnum || !table.size ||
        table.size%16 || (table.info&15)!=1)
      return NL_SYMBOL;
    const auto section=Section(table.section);
    if (!(section.flags&KI_ALLOC) || section.type!=KI_PROGBITS ||
        table.value<section.addr ||
        !Range(table.value-section.addr,table.size,section.size))
      return NL_SYMBOL;
    const auto *entry=elf+section.offset+table.value-section.addr;
    for (uint64_t i=0;i<table.size;i+=16) {
      const auto *name=AddressString(Read(entry+i,8));
      auto value=Read(entry+i+8,8);
      if (!name || !*name) return NL_SYMBOL;
      const bool relative=value>=base && value<=base-BIN_HEADER_SIZE+patch;
      if (relative) value-=base;
      const auto prefix_size=Length(prefix),name_size=Length(name);
      if (value>UINT32_MAX || !Range(at,6+prefix_size+name_size,capacity) ||
          at+6+prefix_size+name_size==capacity)
        return NL_OVERFLOW;
      auto *p=image+at;
      *p=relative?IET_REL32_EXPORT:IET_IMM32_EXPORT;
      Write(p+1,value,4);
      Copy(p+5,prefix,prefix_size);
      Copy(p+5+prefix_size,name,name_size+1);
      at+=6+prefix_size+name_size;
    }
    return NL_OK;
  }
};
}

extern "C" uint8_t *NativeKernelImageCpp(const uint8_t *elf,size_t elf_size,
                                        size_t *size,int64_t *error,void *heap)
{
  if (size) *size=0;
  CKernelImage kernel;
  kernel.elf=elf;
  kernel.size=elf_size;
  auto status=kernel.Sections();
  if (status==NL_OK) status=kernel.Symbols();
  uint8_t *image=nullptr;
  if (status==NL_OK) {
    image=KernelImageAlloc(kernel.limit-(kernel.base-BIN_HEADER_SIZE),heap);
    if (!image) status=NL_MEMORY;
  }
  if (status==NL_OK) status=kernel.SectionsToImage(image);
  uint64_t at=kernel.patch;
  if (status==NL_OK) status=kernel.Exports(kernel.public_exports,"",image,at);
  if (status==NL_OK && kernel.have_native)
    status=kernel.Exports(kernel.native_exports,KI_PREFIX,image,at);
  if (status==NL_OK) {
    at=(at+16)&~uint64_t{15};
    if (at>kernel.limit-(kernel.base-BIN_HEADER_SIZE))
      status=NL_OVERFLOW;
    else {
      Write(image+offsetof(CBinFile,file_size),at,8);
      if (size) *size=at;
    }
  }
  if (status!=NL_OK) {
    KernelImageFree(image);
    image=nullptr;
  }
  if (error) *error=status;
  return image;
}
