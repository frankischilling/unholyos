#include "NativeLink.hpp"
#include "../../Kernel/KernelA.hpp"

extern "C" uint8_t *NativeLinkAlloc(size_t size,void *heap);
extern "C" void NativeLinkFree(void *ptr);

namespace {

// ELF64 object records. Keep these independent of the host's elf.h.
struct CLinkHeader
{
  uint8_t ident[16];
  uint16_t type,machine;
  uint32_t version;
  uint64_t entry,phoff,shoff;
  uint32_t flags;
  uint16_t ehsize,phentsize,phnum,shentsize,shnum,shstrndx;
};

struct CLinkSection
{
  uint32_t name,type;
  uint64_t flags,addr,offset,size;
  uint32_t link,info;
  uint64_t align,entsize;
};

struct CLinkSymbol
{
  uint32_t name;
  uint8_t info,other;
  uint16_t section;
  uint64_t value,size;
};

struct CLinkRela
{
  uint64_t offset,info;
  int64_t addend;
};

static_assert(sizeof(CLinkHeader)==64 && sizeof(CLinkSection)==64 &&
              sizeof(CLinkSymbol)==24 && sizeof(CLinkRela)==24);

enum : uint32_t
{
  LS_PROGBITS=1,LS_SYMTAB=2,LS_STRTAB=3,LS_RELA=4,LS_NOTE=7,LS_NOBITS=8,LS_REL=9,
  LS_DYNSYM=11,LS_INIT_ARRAY=14,LS_FINI_ARRAY=15,LS_PREINIT_ARRAY=16,
  LS_GROUP=17,LS_SYMTAB_SHNDX=18,
  LF_WRITE=1,LF_ALLOC=2,LF_EXEC=4,LF_MERGE=16,LF_STRINGS=32,
  LF_INFO_LINK=64,LF_GROUP=512,LF_TLS=1024,
  LR_64=1,LR_PC32=2,LR_PLT32=4,LR_GOTPCREL=9,LR_32=10,LR_32S=11,LR_GOTPCRELX=41,
  LR_REX_GOTPCRELX=42
};
constexpr uint32_t LINK_NONE=UINT32_MAX;
constexpr uint64_t LINK_LIMIT=uint64_t{1}<<31;

static bool LinkRange(uint64_t offset,uint64_t size,uint64_t limit)
{
  return offset<=limit && size<=limit-offset;
}

static bool LinkAdd(uint64_t &value,uint64_t amount)
{
  if (value>=LINK_LIMIT || amount>=LINK_LIMIT-value)
    return false;
  value+=amount;
  return true;
}

static bool LinkAlign(uint64_t &value,uint64_t align)
{
  if (!align || align>=LINK_LIMIT || (align&(align-1)) || !LinkAdd(value,align-1))
    return false;
  value&=~(align-1);
  return true;
}

static void LinkCopy(void *dst,const void *src,size_t size)
{
  auto *d=static_cast<uint8_t *>(dst);
  auto *s=static_cast<const uint8_t *>(src);
  for (size_t i=0;i<size;i++)
    d[i]=s[i];
}

template<class T>
static T LinkRecord(const uint8_t *bytes,uint64_t offset)
{
  T record;
  LinkCopy(&record,bytes+offset,sizeof(record));
  return record;
}

static bool LinkZero(const void *ptr,size_t size)
{
  auto *p=static_cast<const uint8_t *>(ptr);
  for (size_t i=0;i<size;i++)
    if (p[i])
      return false;
  return true;
}

static size_t LinkLength(const char *p)
{
  size_t n=0;
  while (p[n])
    n++;
  return n;
}

static bool LinkEqual(const char *a,const char *b)
{
  while (*a && *a==*b) {
    a++;
    b++;
  }
  return *a==*b;
}

static bool LinkPrefix(const char *a,const char *b)
{
  while (*b)
    if (*a++!=*b++)
      return false;
  return true;
}

static const char *LinkString(const uint8_t *bytes,const CLinkSection &table,
                              uint64_t offset)
{
  if (offset>=table.size)
    return nullptr;
  const auto *name=reinterpret_cast<const char *>(bytes+table.offset+offset);
  for (uint64_t i=0;i<table.size-offset;i++)
    if (!name[i])
      return name;
  return nullptr;
}

template<class T>
struct CLinkArray
{
  T *body=nullptr;
  ~CLinkArray() { NativeLinkFree(body); }

  bool Alloc(size_t count,void *heap)
  {
    if (!count)
      return true;
    if (count>=LINK_LIMIT/sizeof(T))
      return false;
    body=reinterpret_cast<T *>(NativeLinkAlloc(count*sizeof(T),heap));
    return body!=nullptr;
  }
  T &operator[](size_t i) { return body[i]; }
  const T &operator[](size_t i) const { return body[i]; }
};

struct CLinkSectionInfo
{
  CLinkSection sh;
  uint64_t payload;
  const uint8_t *source;
  const char *name;
  uint32_t symtab,symbol_base,symbol_count;
  uint32_t group;
  const char *group_name;
  bool discarded,live;
  uint8_t output_section;
};

struct CLinkSymbolInfo
{
  CLinkSymbol sym;
  const char *name;
  uint32_t got,import,canonical;
};

enum : uint8_t { LB_ENTRY,LB_EXPORT,LB_NATIVE,LB_HOLYC,LB_DATA };

struct CLinkBinding
{
  const char *symbol_name,*guest_name;
  uint32_t symbol,sites;
  uint8_t kind;
};

struct CLinkRel
{
  uint64_t value;
  int64_t addend;
  uint32_t offset,symbol,type;
  uint8_t width,patch;
  bool first_got;
};

struct CNativeLink
{
  const uint8_t *bytes;
  size_t size;
  void *heap;
  CLinkHeader header;
  CLinkArray<CLinkSectionInfo> sections;
  CLinkArray<CLinkSymbolInfo> symbols;
  CLinkArray<char> binding_text;
  CLinkArray<CLinkBinding> bindings;
  CLinkArray<CLinkRel> rels;
  size_t symtab=0,symbol_count=0,binding_count=0,rel_count=0;
  uint32_t entry=LINK_NONE,absolute_count=0;
  uint64_t payload=0,alignment=16;
  bool multiple=false;
  bool fixed_kernel=false;
};

static CNativeLinkError LinkReadSections(CNativeLink &link,bool groups=false)
{
  if (!link.bytes || link.size<sizeof(CLinkHeader) || link.size>=LINK_LIMIT)
    return NL_HEADER;
  auto &h=link.header;
  h=LinkRecord<CLinkHeader>(link.bytes,0);
  constexpr uint8_t ident[]{0x7F,'E','L','F',2,1,1};
  for (size_t i=0;i<sizeof(ident);i++)
    if (h.ident[i]!=ident[i])
      return NL_HEADER;
  if (h.type!=1 || h.machine!=62 || h.version!=1 || h.flags || h.entry ||
      h.phoff || h.phnum || h.phentsize || h.ehsize!=sizeof(h) ||
      h.shentsize!=sizeof(CLinkSection) || !h.shnum || h.shnum>=0xFF00 ||
      !h.shstrndx || h.shstrndx>=h.shnum || h.shoff<sizeof(h) ||
      !LinkRange(h.shoff,uint64_t(h.shnum)*sizeof(CLinkSection),link.size))
    return NL_HEADER;
  if (!link.sections.Alloc(h.shnum,link.heap))
    return NL_MEMORY;
  for (size_t i=0;i<h.shnum;i++) {
    auto &sh=link.sections[i].sh;
    sh=LinkRecord<CLinkSection>(link.bytes,h.shoff+i*sizeof(sh));
    link.sections[i].source=link.bytes;
    if ((sh.type!=LS_NOBITS && !LinkRange(sh.offset,sh.size,link.size)) ||
        (sh.align && (sh.align&(sh.align-1))))
      return NL_SECTION;
  }
  if (!LinkZero(&link.sections[0].sh,sizeof(CLinkSection)))
    return NL_SECTION;
  const auto &names=link.sections[h.shstrndx].sh;
  if (names.type!=LS_STRTAB || !names.size)
    return NL_SECTION;
  for (size_t i=1;i<h.shnum;i++) {
    auto &s=link.sections[i];
    const auto &sh=s.sh;
    const auto *name=s.name=LinkString(link.bytes,names,sh.name);
    if (!name || (sh.flags&LF_TLS) ||
        (!groups && ((sh.flags&LF_GROUP) || sh.type==LS_GROUP)) ||
        sh.type==LS_INIT_ARRAY || sh.type==LS_FINI_ARRAY ||
        sh.type==LS_PREINIT_ARRAY || sh.type==LS_DYNSYM ||
        sh.type==LS_SYMTAB_SHNDX || sh.type==LS_REL)
      return NL_SECTION;
    // Kernel.ld discards these inputs before placement. GCC can emit an
    // allocated .note.gnu.property even for freestanding objects.
    if (link.fixed_kernel && (LinkEqual(name,".comment") ||
        LinkEqual(name,".eh_frame") || LinkPrefix(name,".note"))) {
      if ((sh.flags&LF_GROUP) || (sh.type!=LS_PROGBITS && sh.type!=LS_NOTE))
        return NL_SECTION;
      s.discarded=true;
      continue;
    }
    if (sh.flags&LF_ALLOC) {
      if ((sh.flags&~uint64_t(LF_WRITE|LF_ALLOC|LF_EXEC|LF_MERGE|LF_STRINGS|LF_GROUP)) ||
          sh.addr || (sh.type!=LS_PROGBITS && sh.type!=LS_NOBITS) ||
          LinkEqual(name,".init") || LinkEqual(name,".fini") ||
          LinkPrefix(name,".ctors") || LinkPrefix(name,".dtors") ||
          LinkPrefix(name,".eh_frame") || LinkPrefix(name,".gcc_except_table") ||
          ((sh.flags&LF_STRINGS) && !(sh.flags&LF_MERGE)) ||
          ((sh.flags&LF_MERGE) && (!sh.entsize || sh.size%sh.entsize)) ||
          (sh.type==LS_NOBITS && (sh.flags&(LF_EXEC|LF_MERGE))))
        return NL_SECTION;
      if (groups)
        continue;
      const auto align=sh.align?sh.align:1;
      if (align>link.alignment)
        link.alignment=align;
      if (!LinkAlign(link.payload,align))
        return NL_OVERFLOW;
      s.payload=link.payload;
      if (!LinkAdd(link.payload,sh.size))
        return NL_OVERFLOW;
    }
    if (sh.type==LS_SYMTAB) {
      if (link.symtab)
        return NL_SECTION;
      link.symtab=i;
    }
  }
  return link.symtab?NL_OK:NL_SECTION;
}

static CNativeLinkError LinkReadSymbols(CNativeLink &link)
{
  const auto &tab=link.sections[link.symtab].sh;
  if (tab.entsize!=sizeof(CLinkSymbol) || !tab.size ||
      tab.size%sizeof(CLinkSymbol) || tab.link>=link.header.shnum)
    return NL_SYMBOL;
  const auto &strings=link.sections[tab.link].sh;
  if (strings.type!=LS_STRTAB || !strings.size)
    return NL_SYMBOL;
  link.symbol_count=tab.size/sizeof(CLinkSymbol);
  if (!tab.info || tab.info>link.symbol_count)
    return NL_SYMBOL;
  if (!link.symbols.Alloc(link.symbol_count,link.heap))
    return NL_MEMORY;
  for (size_t i=0;i<link.symbol_count;i++) {
    auto &s=link.symbols[i];
    s.sym=LinkRecord<CLinkSymbol>(link.bytes,tab.offset+i*sizeof(CLinkSymbol));
    const auto &sym=s.sym;
    s.name=LinkString(link.bytes,strings,sym.name);
    s.got=s.import=LINK_NONE;
    s.canonical=i;
    const unsigned type=sym.info&15,binding=sym.info>>4;
    if (!s.name || type>4 || (binding>2 && !(link.fixed_kernel && binding==10 &&
        type==1 && sym.section && sym.section!=0xFFF1)) || (sym.other&~3U) ||
        (i<tab.info)!=(binding==0))
      return NL_SYMBOL;
    if (!sym.section) {
      if (sym.value || sym.size)
        return NL_SYMBOL;
    } else if (sym.section!=0xFFF1) {
      if (sym.section>=link.header.shnum)
        return NL_SYMBOL;
      const auto &sh=link.sections[sym.section].sh;
      if (sym.value<sh.addr || !LinkRange(sym.value-sh.addr,sym.size,sh.size))
        return NL_SYMBOL;
    }
  }
  for (size_t i=1;i<link.header.shnum;i++) {
    auto &s=link.sections[i];
    s.symtab=link.symtab;
    s.symbol_count=link.symbol_count;
  }
  return LinkZero(&link.symbols[0].sym,sizeof(CLinkSymbol))?NL_OK:NL_SYMBOL;
}

static uint64_t LinkNameHash(const char *name)
{
  uint64_t hash=14695981039346656037ULL;
  while (*name)
    hash=(hash^static_cast<uint8_t>(*name++))*1099511628211ULL;
  return hash;
}

static CNativeLinkError LinkReadGroups(CNativeLink &link)
{
  for (uint32_t i=1;i<link.header.shnum;i++) {
    auto &group=link.sections[i];
    const auto &sh=group.sh;
    if (sh.type!=LS_GROUP)
      continue;
    if (sh.flags || sh.addr || sh.link!=link.symtab || !sh.info ||
        sh.info>=link.symbol_count || sh.align!=4 || sh.entsize!=4 ||
        sh.size<8 || sh.size%4 || LinkRecord<uint32_t>(group.source,sh.offset)!=1)
      return NL_SECTION;
    const auto &signature=link.symbols[sh.info];
    const auto &sym=signature.sym;
    if (!*signature.name || sym.other)
      return NL_SECTION;
    bool allocated=false;
    for (uint64_t p=4;p<sh.size;p+=4) {
      const auto member=LinkRecord<uint32_t>(group.source,sh.offset+p);
      if (member<=i || member>=link.header.shnum)
        return NL_SECTION;
      auto &section=link.sections[member];
      const auto &m=section.sh;
      if (section.group || !(m.flags&LF_GROUP))
        return NL_SECTION;
      if (m.type==LS_RELA) {
        if (m.flags&~uint64_t(LF_GROUP|LF_INFO_LINK))
          return NL_SECTION;
      } else {
        if (!(m.flags&LF_ALLOC) || (m.type!=LS_PROGBITS && m.type!=LS_NOBITS))
          return NL_SECTION;
        allocated=true;
      }
      section.group=i;
    }
    // GCC uses a local, named symbol on the group itself for constructor and
    // destructor aliases. Other signatures name a definition in a member.
    const bool local=!(sym.info>>4) && !(sym.info&15) && sym.section==i &&
                     !sym.value && !sym.size;
    const bool global=(sym.info>>4) && (sym.info&15)<=2 && sym.section &&
        sym.section<link.header.shnum && link.sections[sym.section].group==i &&
        (link.sections[sym.section].sh.flags&LF_ALLOC);
    if (!allocated || (!local && !global))
      return NL_SECTION;
    group.group_name=signature.name;
  }
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &s=link.sections[i];
    const auto &sh=s.sh;
    if (bool(sh.flags&LF_GROUP)!=bool(s.group))
      return NL_SECTION;
    if (sh.type==LS_RELA) {
      if (sh.link!=link.symtab || !sh.info || sh.info>=link.header.shnum)
        return NL_RELOCATION;
      if (s.group!=link.sections[sh.info].group)
        return NL_SECTION;
    }
  }
  return NL_OK;
}

static CNativeLinkError LinkSelectGroups(CNativeLink &link)
{
  size_t count=0,slots=1;
  for (size_t i=1;i<link.header.shnum;i++)
    if (link.sections[i].group_name) count++;
  if (count) {
    while (slots<count*2) slots*=2;
    CLinkArray<uint32_t> table;
    if (!table.Alloc(slots,link.heap)) return NL_MEMORY;
    for (uint32_t i=1;i<link.header.shnum;i++) {
      auto &s=link.sections[i];
      if (!s.group_name) continue;
      size_t bucket=LinkNameHash(s.group_name)&(slots-1);
      while (table[bucket] &&
             !LinkEqual(s.group_name,link.sections[table[bucket]].group_name))
        bucket=(bucket+1)&(slots-1);
      if (table[bucket]) {
        if (link.sections[table[bucket]].symtab==s.symtab)
          return NL_SECTION;
        s.discarded=true;
      }
      table[bucket]=i;
    }
  }
  for (size_t i=1;i<link.header.shnum;i++) {
    auto &s=link.sections[i];
    if (s.group && link.sections[s.group].discarded)
      s.discarded=true;
    if (!s.discarded && (s.sh.flags&LF_ALLOC)) {
      const auto align=s.sh.align?s.sh.align:1;
      if (align>link.alignment) link.alignment=align;
      if (!LinkAlign(link.payload,align)) return NL_OVERFLOW;
      s.payload=link.payload;
      if (!LinkAdd(link.payload,s.sh.size)) return NL_OVERFLOW;
    }
  }
  return NL_OK;
}

static bool LinkDiscarded(const CNativeLink &link,const CLinkSymbol &sym)
{
  return sym.section && sym.section<link.header.shnum &&
         link.sections[sym.section].discarded;
}

static CNativeLinkError LinkResolveSymbols(CNativeLink &link)
{
  // Keep file-local names distinct, including assembler labels and section
  // symbols. A strong definition wins over a weak one; otherwise keep the
  // first weak definition in input order.
  size_t slots=1;
  while (slots<link.symbol_count*2)
    slots*=2;
  CLinkArray<uint32_t> table;
  if (!table.Alloc(slots,link.heap))
    return NL_MEMORY;
  auto bucket=[&](const char *name) -> uint32_t & {
    size_t i=LinkNameHash(name)&(slots-1);
    while (table[i] && !LinkEqual(name,link.symbols[table[i]].name))
      i=(i+1)&(slots-1);
    return table[i];
  };
  for (uint32_t i=1;i<link.symbol_count;i++) {
    auto &s=link.symbols[i];
    if (!(s.sym.info>>4))
      continue;
    if (!*s.name || s.sym.other ||
        (s.sym.info&15)>2 || (!link.fixed_kernel && s.sym.section==0xFFF1))
      return NL_SYMBOL;
    if ((s.sym.info>>4)==10 && !link.sections[s.sym.section].group)
      return NL_SYMBOL;
    if (LinkDiscarded(link,s.sym))
      continue;
    auto &index=bucket(s.name);
    if (!index) {
      index=i;
      continue;
    }
    auto &prior=link.symbols[index];
    const auto type=s.sym.info&15,prior_type=prior.sym.info&15;
    const bool strong=(s.sym.info>>4)!=2,prior_strong=(prior.sym.info>>4)!=2;
    if ((type && prior_type && type!=prior_type) ||
        (s.sym.section && prior.sym.section && strong && prior_strong))
      return NL_SYMBOL;
    if ((s.sym.section && !prior.sym.section) ||
        (strong && !prior_strong && (s.sym.section || !prior.sym.section)) ||
        (!s.sym.section && !prior.sym.section && strong==prior_strong && type && !prior_type)) {
      if (!type)
        s.sym.info|=prior_type;
      index=i;
    } else if (!prior_type)
      prior.sym.info|=type;
  }
  for (uint32_t i=1;i<link.symbol_count;i++) {
    auto &s=link.symbols[i];
    if (!(s.sym.info>>4)) {
      if (LinkDiscarded(link,s.sym)) s.canonical=LINK_NONE;
      continue;
    }
    const auto index=bucket(s.name);
    if (LinkDiscarded(link,s.sym)) {
      // A retained relocation to a discarded definition must resolve to a
      // live definition, never to a null weak symbol or a manifest import.
      if (!index || !link.symbols[index].sym.section) {
        s.canonical=LINK_NONE;
        continue;
      }
      const auto type=s.sym.info&15,other=link.symbols[index].sym.info&15;
      if (type && other && type!=other) return NL_SYMBOL;
    }
    s.canonical=index;
  }
  return NL_OK;
}

static CNativeLinkError LinkReadObjects(CNativeLink &link,const CNativeLinkObject *objects,
                                       size_t count)
{
  if (!objects || count<2 || count>NATIVE_LINK_MAX_OBJECTS)
    return NL_HEADER;
  uint64_t sections=1,symbols=1,input_size=0;
  for (size_t i=0;i<count;i++) {
    CNativeLink object;
    object.bytes=objects[i].body;
    object.size=objects[i].size;
    object.heap=link.heap;
    object.fixed_kernel=link.fixed_kernel;
    if (!LinkAdd(input_size,object.size))
      return NL_OVERFLOW;
    auto status=LinkReadSections(object,true);
    if (status==NL_OK) status=LinkReadSymbols(object);
    if (status==NL_OK) status=LinkReadGroups(object);
    if (status!=NL_OK) return status;
    if (!LinkAdd(sections,object.header.shnum-1) || sections>=0xFF00 ||
        !LinkAdd(symbols,object.symbol_count-1))
      return NL_OVERFLOW;
  }
  if (!link.sections.Alloc(sections,link.heap) || !link.symbols.Alloc(symbols,link.heap))
    return NL_MEMORY;
  link.header.shnum=sections;
  link.symbol_count=symbols;
  link.multiple=true;
  uint32_t section_base=0,symbol_base=0;
  for (size_t i=0;i<count;i++) {
    CNativeLink object;
    object.bytes=objects[i].body;
    object.size=objects[i].size;
    object.heap=link.heap;
    object.fixed_kernel=link.fixed_kernel;
    auto status=LinkReadSections(object,true);
    if (status==NL_OK) status=LinkReadSymbols(object);
    if (status==NL_OK) status=LinkReadGroups(object);
    if (status!=NL_OK) return status;
    for (size_t j=1;j<object.header.shnum;j++) {
      auto &s=link.sections[section_base+j];
      s=object.sections[j];
      if (s.group) s.group+=section_base;
      if (s.sh.type==LS_RELA) {
        if (s.sh.link!=object.symtab || !s.sh.info ||
            s.sh.info>=object.header.shnum)
          return NL_RELOCATION;
        s.sh.link+=section_base;
        s.sh.info+=section_base;
      }
      s.symtab+=section_base;
      s.symbol_base=symbol_base;
    }
    for (size_t j=1;j<object.symbol_count;j++) {
      auto &s=link.symbols[symbol_base+j];
      s=object.symbols[j];
      if (s.sym.section && s.sym.section!=0xFFF1)
        s.sym.section+=section_base;
      s.canonical=symbol_base+j;
    }
    section_base+=object.header.shnum-1;
    symbol_base+=object.symbol_count-1;
  }
  auto status=LinkSelectGroups(link);
  return status==NL_OK?LinkResolveSymbols(link):status;
}

static bool LinkSymbolOffset(const CNativeLink &link,uint32_t index,uint64_t &offset)
{
  const auto &sym=link.symbols[index].sym;
  if (!sym.section || sym.section>=link.header.shnum ||
      !(link.sections[sym.section].sh.flags&LF_ALLOC) ||
      link.sections[sym.section].discarded || (sym.info&15)==4)
    return false;
  offset=link.sections[sym.section].payload+sym.value;
  return true;
}

static uint32_t LinkFindSymbol(const CNativeLink &link,const char *name)
{
  uint32_t result=LINK_NONE;
  for (uint32_t i=1;i<link.symbol_count;i++)
    if ((!link.multiple || ((link.symbols[i].sym.info>>4) &&
         link.symbols[i].canonical==i)) && LinkEqual(name,link.symbols[i].name)) {
      if (result!=LINK_NONE)
        return LINK_NONE;
      result=i;
    }
  return result;
}

static bool LinkSpace(char c)
{
  return c==' ' || c=='\t' || c=='\r' || c=='\v' || c=='\f';
}

static bool LinkBind(CNativeLink &link,char **words,size_t count)
{
  uint8_t kind;
  if (LinkEqual(words[0],"entry") && count==2)
    kind=LB_ENTRY;
  else if (LinkEqual(words[0],"export") && count==3)
    kind=LB_EXPORT;
  else if (LinkEqual(words[0],"import") && count==4) {
    if (LinkEqual(words[1],"native"))
      kind=LB_NATIVE;
    else if (LinkEqual(words[1],"holyc"))
      kind=LB_HOLYC;
    else if (LinkEqual(words[1],"data"))
      kind=LB_DATA;
    else
      return false;
  } else
    return false;
  const bool imported=kind>=LB_NATIVE;
  const char *symbol=words[imported?2:1];
  const char *guest=kind==LB_ENTRY?nullptr:words[imported?3:2];
  constexpr const char *prefix="__unholyos_sysv.";
  if ((kind==LB_NATIVE && (!LinkPrefix(guest,prefix) || LinkEqual(guest,prefix))) ||
      (kind==LB_HOLYC && LinkPrefix(guest,prefix)))
    return false;
  for (size_t i=0;i<link.binding_count;i++) {
    const auto &prior=link.bindings[i];
    if (kind==LB_ENTRY && prior.kind==LB_ENTRY)
      return false;
    if (guest && prior.guest_name && LinkEqual(guest,prior.guest_name))
      return false;
    if (LinkEqual(symbol,prior.symbol_name) &&
        (imported || prior.kind>=LB_NATIVE || kind==prior.kind))
      return false;
  }
  const auto index=LinkFindSymbol(link,symbol);
  if (index==LINK_NONE)
    return false;
  auto &s=link.symbols[index];
  unsigned type=s.sym.info&15;
  if (imported) {
    if (s.sym.section || type>2 ||
        (kind==LB_DATA && type==2) || (kind!=LB_DATA && type==1))
      return false;
    s.import=link.binding_count;
  } else {
    uint64_t offset;
    if (!LinkSymbolOffset(link,index,offset) || type>2 ||
        s.sym.value>=link.sections[s.sym.section].sh.size ||
        (kind==LB_ENTRY &&
         (!(link.sections[s.sym.section].sh.flags&LF_EXEC) || type==1)))
      return false;
    if (kind==LB_ENTRY)
      link.entry=index;
  }
  link.bindings[link.binding_count++]={symbol,guest,index,0,kind};
  return true;
}

static CNativeLinkError LinkReadBindings(CNativeLink &link,const char *text,size_t size)
{
  if (!text || !size || size>=LINK_LIMIT-1)
    return NL_BINDING;
  size_t lines=1;
  for (size_t i=0;i<size;i++) {
    if (!text[i])
      return NL_BINDING;
    if (text[i]=='\n')
      lines++;
  }
  if (!link.binding_text.Alloc(size+1,link.heap) ||
      !link.bindings.Alloc(lines,link.heap))
    return NL_MEMORY;
  LinkCopy(link.binding_text.body,text,size);
  auto *line=link.binding_text.body;
  auto *end=line+size;
  while (line<end) {
    auto *next=line;
    while (next<end && *next!='\n')
      next++;
    *next=0;
    char *words[4];
    size_t count=0;
    while (*line) {
      if (LinkSpace(*line)) {
        line++;
        continue;
      }
      if (*line=='#')
        break;
      if (count==4)
        return NL_BINDING;
      words[count++]=line;
      while (*line && !LinkSpace(*line) && *line!='#') {
        const auto c=static_cast<uint8_t>(*line);
        if (c<32 || c==127)
          return NL_BINDING;
        line++;
      }
      if (*line=='#') {
        *line=0;
        break;
      }
      if (*line)
        *line++=0;
    }
    if (count && !LinkBind(link,words,count))
      return NL_BINDING;
    line=next+1;
  }
  return link.entry!=LINK_NONE?NL_OK:NL_BINDING;
}

static bool LinkIsGot(uint32_t type)
{
  return type==LR_GOTPCREL || type==LR_GOTPCRELX || type==LR_REX_GOTPCRELX;
}

static bool LinkWeakZero(const CLinkSymbolInfo &s)
{
  return !s.sym.section && (s.sym.info>>4)==2 && (s.sym.info&15)<=2 &&
         !s.sym.other && *s.name &&
         s.import==LINK_NONE;
}

static void LinkRelSort(CLinkRel *body,size_t count)
{
  // In-place heapsort keeps large compiler objects off the task stack.
  auto sift=[&](size_t root,size_t end) {
    while (root<end/2) {
      size_t child=root*2+1;
      if (child+1<end && body[child].offset<body[child+1].offset)
        child++;
      if (body[root].offset>=body[child].offset)
        break;
      auto tmp=body[root];
      body[root]=body[child];
      body[child]=tmp;
      root=child;
    }
  };
  for (size_t n=count/2;n;n--)
    sift(n-1,count);
  for (size_t n=count;n>1;) {
    --n;
    auto tmp=body[0];
    body[0]=body[n];
    body[n]=tmp;
    sift(0,n);
  }
}

static CNativeLinkError LinkReadRelocations(CNativeLink &link)
{
  uint64_t count=0;
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &section=link.sections[i];
    const auto &sh=section.sh;
    if (sh.type!=LS_RELA)
      continue;
    if (sh.link!=section.symtab || !sh.info || sh.info>=link.header.shnum ||
        sh.entsize!=sizeof(CLinkRela) || sh.size%sizeof(CLinkRela))
      return NL_RELOCATION;
    if (!link.sections[sh.info].discarded && (link.sections[sh.info].sh.flags&LF_ALLOC) &&
        !LinkAdd(count,sh.size/sizeof(CLinkRela)))
      return NL_OVERFLOW;
  }
  if (!link.rels.Alloc(count,link.heap))
    return NL_MEMORY;
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &section=link.sections[i];
    const auto &sh=section.sh;
    if (sh.type!=LS_RELA)
      continue;
    const auto &target=link.sections[sh.info];
    for (uint64_t p=0;p<sh.size;p+=sizeof(CLinkRela)) {
      const auto rela=LinkRecord<CLinkRela>(section.source,sh.offset+p);
      const uint32_t local=rela.info>>32,type=rela.info;
      if (local>=section.symbol_count || rela.offset>target.sh.size)
        return NL_RELOCATION;
      if (!(target.sh.flags&LF_ALLOC) || !type)
        continue;
      const uint8_t width=type==LR_64?8:4;
      if (!local || (type!=LR_64 && type!=LR_PC32 && type!=LR_PLT32 &&
                      !LinkIsGot(type)) ||
          !LinkRange(rela.offset,width,target.sh.size))
        return NL_RELOCATION;
      if (target.discarded)
        continue;
      const auto &original=link.symbols[section.symbol_base+local];
      const auto &sym=original.sym;
      if (!(sym.info>>4) && sym.section && sym.section<link.header.shnum) {
        const auto group=link.sections[sym.section].group;
        if (group && group!=target.group)
          return NL_RELOCATION;
      }
      const uint32_t symbol=original.canonical;
      if (symbol>=link.symbol_count)
        return NL_RELOCATION;
      const auto &s=link.symbols[symbol];
      if (LinkWeakZero(s)) {
        // TOSB can represent a zero absolute value or GOT slot, but cannot
        // relocate a direct displacement to address zero at load time.
        if (type!=LR_64 && !LinkIsGot(type))
          return NL_RELOCATION;
      } else if (!s.sym.section) {
        if (s.import==LINK_NONE ||
            (type==LR_64 && rela.addend!=0) ||
            ((type==LR_PC32 || type==LR_PLT32) && rela.addend!=-4) ||
            (type==LR_PLT32 && link.bindings[s.import].kind==LB_DATA))
          return NL_RELOCATION;
      } else {
        uint64_t offset;
        if (!LinkSymbolOffset(link,symbol,offset))
          return NL_RELOCATION;
      }
      link.rels[link.rel_count++]={0,rela.addend,
          uint32_t(target.payload+rela.offset),symbol,type,width,0,false};
    }
  }
  LinkRelSort(link.rels.body,link.rel_count);
  for (size_t i=1;i<link.rel_count;i++)
    if (uint64_t(link.rels[i-1].offset)+link.rels[i-1].width>link.rels[i].offset)
      return NL_RELOCATION;
  return NL_OK;
}

static CNativeLinkError LinkLayout(CNativeLink &link)
{
  for (size_t i=0;i<link.rel_count;i++) {
    auto &r=link.rels[i];
    auto &s=link.symbols[r.symbol];
    if (LinkIsGot(r.type) && s.got==LINK_NONE) {
      if (!LinkAlign(link.payload,8))
        return NL_OVERFLOW;
      s.got=link.payload;
      r.first_got=true;
      if (!LinkAdd(link.payload,8))
        return NL_OVERFLOW;
      if (LinkWeakZero(s))
        continue;
      if (!s.sym.section)
        link.bindings[s.import].sites++;
      else
        link.absolute_count++;
    }
  }
  for (size_t i=0;i<link.rel_count;i++) {
    auto &r=link.rels[i];
    const auto &s=link.symbols[r.symbol];
    uint64_t target;
    if (LinkIsGot(r.type)) {
      target=s.got;
      uint64_t value;
      if (s.sym.section && (!LinkSymbolOffset(link,r.symbol,value) || value>=link.payload))
        return NL_RELOCATION;
    } else if (LinkWeakZero(s)) {
      r.value=uint64_t(r.addend);
      continue;
    } else if (!s.sym.section) {
      r.patch=r.type==LR_64?IET_IMM_I64:IET_REL_I32;
      link.bindings[s.import].sites++;
      continue;
    } else if (!LinkSymbolOffset(link,r.symbol,target))
      return NL_RELOCATION;
    if (r.type==LR_64) {
      if (r.addend<-int64_t(target) || r.addend>=int64_t(link.payload)-int64_t(target))
        return NL_OVERFLOW;
      r.value=target+uint64_t(r.addend);
      r.patch=IET_ABS_ADDR;
      link.absolute_count++;
    } else {
      const auto difference=int64_t(target)-int64_t(r.offset);
      if (r.addend<int64_t(INT32_MIN)-difference ||
          r.addend>int64_t(INT32_MAX)-difference)
        return NL_OVERFLOW;
      r.value=uint32_t(difference+r.addend);
    }
  }
  for (size_t i=0;i<link.binding_count;i++)
    if (link.bindings[i].kind>=LB_NATIVE && !link.bindings[i].sites)
      return NL_BINDING;
  return NL_OK;
}

static void LinkWrite(uint8_t *bytes,uint64_t value,size_t width)
{
  for (size_t i=0;i<width;i++) {
    bytes[i]=value;
    value>>=8;
  }
}

static uint8_t *LinkPatch(uint8_t *p,uint8_t type,uint32_t value,const char *name=nullptr)
{
  *p++=type;
  LinkWrite(p,value,4);
  p+=4;
  if (name)
    while (*name)
      *p++=*name++;
  *p++=0;
  return p;
}

static CNativeLinkError LinkImage(CNativeLink &link,uint8_t *&result,size_t &size)
{
  uint64_t patch=7;
  for (size_t i=0;i<link.binding_count;i++) {
    const auto &b=link.bindings[i];
    if (b.kind==LB_EXPORT && !LinkAdd(patch,6+LinkLength(b.guest_name)))
      return NL_OVERFLOW;
    if (b.kind>=LB_NATIVE &&
        !LinkAdd(patch,6*uint64_t(b.sites)+LinkLength(b.guest_name)))
      return NL_OVERFLOW;
  }
  if (link.absolute_count && !LinkAdd(patch,6+4*uint64_t(link.absolute_count)))
    return NL_OVERFLOW;
  uint64_t patch_offset=BIN_HEADER_SIZE,file_size;
  if (!LinkAdd(patch_offset,link.payload))
    return NL_OVERFLOW;
  file_size=patch_offset;
  if (!LinkAdd(file_size,patch) || !LinkAlign(file_size,16))
    return NL_OVERFLOW;
  uint64_t allocation=file_size;
  if (!LinkAdd(allocation,link.alignment-1) ||
      !LinkAdd(allocation,sizeof(int64_t)) ||
      !LinkAdd(allocation,(0-uint64_t(BIN_HEADER_SIZE))&(link.alignment-1)))
    return NL_OVERFLOW;
  auto *bytes=NativeLinkAlloc(file_size,link.heap);
  if (!bytes)
    return NL_MEMORY;
  LinkWrite(bytes,0x1EEB,2);
  for (auto n=link.alignment;n>1;n>>=1)
    bytes[2]++;
  LinkWrite(bytes+4,BIN_SIGNATURE_VAL,4);
  LinkWrite(bytes+8,INVALID_PTR,8);
  LinkWrite(bytes+16,patch_offset,8);
  LinkWrite(bytes+24,file_size,8);
  auto *body=bytes+BIN_HEADER_SIZE;
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &s=link.sections[i];
    if (!s.discarded && (s.sh.flags&LF_ALLOC) && s.sh.type==LS_PROGBITS)
      LinkCopy(body+s.payload,s.source+s.sh.offset,s.sh.size);
  }
  for (size_t i=0;i<link.rel_count;i++) {
    const auto &r=link.rels[i];
    const auto &s=link.symbols[r.symbol];
    LinkWrite(body+r.offset,r.value,r.width);
    if (r.first_got && s.sym.section) {
      uint64_t value=0;
      LinkSymbolOffset(link,r.symbol,value);
      LinkWrite(body+s.got,value,8);
    }
  }
  auto *p=bytes+patch_offset;
  for (size_t i=0;i<link.binding_count;i++) {
    const auto &b=link.bindings[i];
    if (b.kind==LB_EXPORT) {
      uint64_t offset=0;
      LinkSymbolOffset(link,b.symbol,offset);
      p=LinkPatch(p,IET_REL32_EXPORT,offset,b.guest_name);
    }
  }
  if (link.absolute_count) {
    p=LinkPatch(p,IET_ABS_ADDR,link.absolute_count);
    for (size_t i=0;i<link.rel_count;i++)
      if (link.rels[i].patch==IET_ABS_ADDR) {
        LinkWrite(p,link.rels[i].offset,4);
        p+=4;
      }
    for (size_t i=0;i<link.rel_count;i++) {
      const auto &r=link.rels[i];
      const auto &s=link.symbols[r.symbol];
      if (r.first_got && s.sym.section) {
        LinkWrite(p,s.got,4);
        p+=4;
      }
    }
  }
  for (size_t i=0;i<link.binding_count;i++) {
    const auto &b=link.bindings[i];
    if (b.kind<LB_NATIVE)
      continue;
    const char *name=b.guest_name;
    for (size_t j=0;j<link.rel_count;j++) {
      const auto &r=link.rels[j];
      if (r.symbol==b.symbol && (r.patch==IET_IMM_I64 || r.patch==IET_REL_I32)) {
        p=LinkPatch(p,r.patch,r.offset,name);
        name=nullptr;
      }
    }
    const auto got=link.symbols[b.symbol].got;
    if (got!=LINK_NONE)
      p=LinkPatch(p,IET_IMM_I64,got,name);
  }
  uint64_t entry=0;
  LinkSymbolOffset(link,link.entry,entry);
  p=LinkPatch(p,IET_MAIN,entry);
  *p++=IET_END;
  if (uint64_t(p-bytes)!=patch_offset+patch) {
    NativeLinkFree(bytes);
    return NL_RELOCATION;
  }
  result=bytes;
  size=file_size;
  return NL_OK;
}

// Fixed-address kernel linking shares the ELF reader and COMDAT selection,
// but has its own section layout and no TOSB load-time relocations.
enum : uint8_t
{
  KS_BOOT16=1,KS_BOOT32,KS_BOOT64,KS_TEXT,KS_RODATA,KS_DATA,KS_EXPORTS,
  KS_BSS,KS_NAMES,KS_SYMS,KS_STRINGS,KS_COUNT
};

constexpr const char *kernel_sections[KS_COUNT]={
  "",".boot16",".boot32",".boot64",".text",".rodata",".data",
  ".kernel_exports",".bss",".shstrtab",".symtab",".strtab"
};

constexpr const char *kernel_definitions[]={
  "SYS_KERNEL_END","__core0_32bit_offset","__sys_run_level_offset",
  "__patch_table_offset","__kernel_image_limit","__bss_start","__bss_end",
  "__page_table_base","__kernel_compile_time"
};
constexpr size_t KS_DEFINITION_COUNT=sizeof(kernel_definitions)/sizeof(*kernel_definitions);
constexpr uint64_t KS_BASE=0x7C00,KS_LIMIT=0x96600,KS_BSS_BASE=0x102000;

struct CKernelLink
{
  CLinkSection output[KS_COUNT]{};
  uint64_t definitions[KS_DEFINITION_COUNT]{};
};

static unsigned KernelDefinition(const char *name)
{
  for (unsigned i=0;i<KS_DEFINITION_COUNT;i++)
    if (LinkEqual(name,kernel_definitions[i]))
      return i;
  return KS_DEFINITION_COUNT;
}

static unsigned KernelSection(const char *name)
{
  for (unsigned i=KS_BOOT16;i<=KS_BSS;i++)
    if (LinkEqual(name,kernel_sections[i]))
      return i;
  if (LinkPrefix(name,".text.")) return KS_TEXT;
  if (LinkPrefix(name,".rodata.")) return KS_RODATA;
  if (LinkPrefix(name,".data.")) return KS_DATA;
  if (LinkEqual(name,".kernel_export_names")) return KS_EXPORTS;
  if (LinkPrefix(name,".bss")) return KS_BSS;
  return 0;
}

static CNativeLinkError KernelReachable(CNativeLink &link)
{
  uint64_t capacity=0;
  for (size_t i=1;i<link.header.shnum;i++) {
    auto &s=link.sections[i];
    if (!(s.sh.flags&LF_ALLOC) || s.discarded)
      continue;
    const auto kind=KernelSection(s.name);
    const auto flags=s.sh.flags&(LF_WRITE|LF_EXEC);
    if (!kind || (kind<=KS_TEXT?flags!=LF_EXEC:
        (kind==KS_DATA || kind==KS_BSS?flags!=LF_WRITE:flags!=0)) ||
        ((kind==KS_BSS)!=(s.sh.type==LS_NOBITS)))
      return NL_SECTION;
    s.output_section=kind;
    s.live=kind<=KS_BOOT64 || kind==KS_EXPORTS;
  }
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &s=link.sections[i];
    if (s.sh.type!=LS_RELA)
      continue;
    if (s.sh.link!=s.symtab || !s.sh.info || s.sh.info>=link.header.shnum ||
        s.sh.entsize!=sizeof(CLinkRela) || s.sh.size%sizeof(CLinkRela))
      return NL_RELOCATION;
    const auto &target=link.sections[s.sh.info];
    if ((target.sh.flags&LF_ALLOC) && !LinkAdd(capacity,s.sh.size/sizeof(CLinkRela)))
      return NL_OVERFLOW;
    for (uint64_t at=0;at<s.sh.size;at+=sizeof(CLinkRela)) {
      const auto r=LinkRecord<CLinkRela>(s.source,s.sh.offset+at);
      const uint32_t local=r.info>>32,type=r.info;
      if (local>=s.symbol_count || r.offset>target.sh.size)
        return NL_RELOCATION;
      if (!(target.sh.flags&LF_ALLOC) || !type)
        continue;
      const unsigned width=type==LR_64?8:4;
      if (!local || target.sh.type!=LS_PROGBITS ||
          !LinkRange(r.offset,width,target.sh.size) ||
          (type!=LR_64 && type!=LR_PC32 && type!=LR_PLT32 &&
           type!=LR_32 && type!=LR_32S && !LinkIsGot(type)))
        return NL_RELOCATION;
    }
  }
  // The linker script keeps the three boot sections and export records.
  // Follow every retained relocation and retain complete selected groups.
  bool changed;
  do {
    changed=false;
    for (size_t i=1;i<link.header.shnum;i++) {
      auto &s=link.sections[i];
      if (s.live && s.group && !link.sections[s.group].live) {
        link.sections[s.group].live=true;
        changed=true;
      }
      if (!s.live && !s.discarded && s.output_section && s.group &&
          link.sections[s.group].live) {
        s.live=true;
        changed=true;
      }
      if (s.sh.type!=LS_RELA || !link.sections[s.sh.info].output_section ||
          !link.sections[s.sh.info].live)
        continue;
      for (uint64_t at=0;at<s.sh.size;at+=sizeof(CLinkRela)) {
        const auto r=LinkRecord<CLinkRela>(s.source,s.sh.offset+at);
        if (!uint32_t(r.info))
          continue;
        const auto &original=link.symbols[s.symbol_base+(r.info>>32)];
        if (!(original.sym.info>>4) && original.sym.section &&
            original.sym.section<link.header.shnum) {
          const auto group=link.sections[original.sym.section].group;
          if (group && group!=link.sections[s.sh.info].group)
            return NL_RELOCATION;
        }
        if (original.canonical>=link.symbol_count)
          return NL_RELOCATION;
        const auto &sym=link.symbols[original.canonical];
        const auto section=sym.sym.section;
        if (!section) {
          if ((sym.sym.info>>4)!=2 && KernelDefinition(sym.name)==KS_DEFINITION_COUNT)
            return NL_SYMBOL;
        } else if (section!=0xFFF1) {
          auto &dependency=link.sections[section];
          if (!dependency.output_section || dependency.discarded)
            return NL_RELOCATION;
          // The packer replaces .kernel_exports with the boot patch table.
          // Its actual input symbols cannot be referenced by packed sections.
          // The undefined script symbol SYS_KERNEL_END is handled above.
          if (dependency.output_section==KS_EXPORTS &&
              link.sections[s.sh.info].output_section!=KS_EXPORTS)
            return NL_RELOCATION;
          if (!dependency.live) {
            dependency.live=true;
            changed=true;
          }
        }
      }
    }
  } while (changed);
  if (!link.rels.Alloc(capacity,link.heap))
    return NL_MEMORY;
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &s=link.sections[i];
    if (s.sh.type!=LS_RELA || !link.sections[s.sh.info].output_section ||
        !link.sections[s.sh.info].live)
      continue;
    for (uint64_t at=0;at<s.sh.size;at+=sizeof(CLinkRela)) {
      const auto r=LinkRecord<CLinkRela>(s.source,s.sh.offset+at);
      const uint32_t type=r.info;
      if (!type)
        continue;
      const auto symbol=link.symbols[s.symbol_base+(r.info>>32)].canonical;
      if (LinkIsGot(type))
        link.symbols[symbol].got=0;
      link.rels[link.rel_count++]={s.sh.info,r.addend,uint32_t(r.offset),
          symbol,type,uint8_t(type==LR_64?8:4),0,false};
    }
  }
  return NL_OK;
}

static CNativeLinkError KernelLayout(CNativeLink &link,CKernelLink &kernel,uint64_t stamp)
{
  uint64_t at=KS_BASE;
  for (unsigned kind=KS_BOOT16;kind<=KS_BSS;kind++) {
    auto &out=kernel.output[kind];
    out.type=kind==KS_BSS?LS_NOBITS:LS_PROGBITS;
    out.flags=LF_ALLOC|(kind<=KS_TEXT?uint64_t{LF_EXEC}:
        kind==KS_DATA || kind==KS_BSS?uint64_t{LF_WRITE}:0);
    out.align=1;
    for (size_t i=1;i<link.header.shnum;i++) {
      const auto &s=link.sections[i];
      if (s.live && s.output_section==kind && s.sh.align>out.align)
        out.align=s.sh.align;
    }
    if (kind==KS_DATA && out.align<8)
      out.align=8;
    if (kind==KS_EXPORTS)
      out.align=16;
    if (kind==KS_BSS) {
      // Kernel.ld reserves SYS_FIXED_AREA through the start of BSS.
      if (at>SYS_FIXED_AREA)
        return NL_OVERFLOW;
      at=KS_BSS_BASE;
    }
    if (!LinkAlign(at,out.align))
      return NL_OVERFLOW;
    out.addr=at;
    auto place=[&](CLinkSectionInfo &s) {
      if (!LinkAlign(at,s.sh.align?s.sh.align:1))
        return false;
      s.payload=at;
      return LinkAdd(at,s.sh.size);
    };
    if (kind==KS_BSS) {
      // Kernel.ld sorts the BSS inputs by decreasing alignment.
      for (auto align=out.align;align;align>>=1)
        for (size_t i=1;i<link.header.shnum;i++) {
          auto &s=link.sections[i];
          if (s.live && s.output_section==kind &&
              (s.sh.align?s.sh.align:1)==align && !place(s))
            return NL_OVERFLOW;
        }
    } else {
      for (size_t i=1;i<link.header.shnum;i++) {
        auto &s=link.sections[i];
        if (s.live && s.output_section==kind && !place(s))
          return NL_OVERFLOW;
      }
    }
    if (kind==KS_DATA)
      for (size_t i=1;i<link.symbol_count;i++)
        if (link.symbols[i].got==0) {
          if (!LinkAlign(at,8))
            return NL_OVERFLOW;
          link.symbols[i].got=at;
          if (!LinkAdd(at,8))
            return NL_OVERFLOW;
        }
    out.size=at-out.addr;
  }
  uint64_t base=0,core=0,run=0,time=0;
  const auto boot=kernel.output[KS_BOOT16];
  const auto patch=kernel.output[KS_EXPORTS].addr;
  const auto bss_end=kernel.output[KS_BSS].addr+kernel.output[KS_BSS].size;
  auto symbol=[&](const char *name,unsigned kind,size_t width,uint64_t &value) {
    const auto index=LinkFindSymbol(link,name);
    if (index==LINK_NONE || !LinkSymbolOffset(link,index,value))
      return false;
    const auto &sym=link.symbols[index].sym;
    const auto &s=link.sections[sym.section];
    return s.live && s.output_section==kind &&
           LinkRange(sym.value,width,s.sh.size);
  };
  // KStart16.asm begins SYS_KERNEL with a near rel16 jump and stores the
  // run level and timestamp as DD and DQ. KStart32.asm begins executable code.
  if (!symbol("SYS_KERNEL",KS_BOOT16,3,base) ||
      !symbol("CORE0_32BIT_INIT",KS_BOOT32,1,core) ||
      !symbol("SYS_RUN_LEVEL",KS_BOOT16,sizeof(uint32_t),run) ||
      !symbol("SYS_COMPILE_TIME",KS_BOOT16,sizeof(uint64_t),time))
    return NL_SYMBOL;
  if (boot.addr!=KS_BASE || base!=KS_BASE+BIN_HEADER_SIZE ||
      time<boot.addr || time+8>boot.addr+512 || boot.size>0x10020 ||
      core<base || run<base || patch>=KS_LIMIT ||
      kernel.output[KS_BSS].addr!=KS_BSS_BASE || bss_end>=0x1000000)
    return NL_OVERFLOW;
  kernel.definitions[0]=patch;
  kernel.definitions[1]=core-base;
  kernel.definitions[2]=run-base;
  kernel.definitions[3]=patch-KS_BASE;
  kernel.definitions[4]=KS_LIMIT;
  kernel.definitions[5]=KS_BSS_BASE;
  kernel.definitions[6]=bss_end;
  kernel.definitions[7]=bss_end;
  if (!LinkAlign(kernel.definitions[7],4096) || kernel.definitions[7]>=0x1000000)
    return NL_OVERFLOW;
  kernel.definitions[8]=stamp;
  unsigned tables=0;
  for (size_t i=1;i<link.symbol_count;i++) {
    const auto &s=link.symbols[i];
    if (s.canonical==i && (s.sym.info>>4) && s.sym.section &&
        KernelDefinition(s.name)!=KS_DEFINITION_COUNT)
      return NL_SYMBOL;
    unsigned bit=0;
    if (LinkEqual(s.name,"kernel_exports")) bit=1;
    else if (LinkEqual(s.name,"kernel_native_exports")) bit=2;
    if (bit && s.sym.section && s.canonical==i) {
      if ((tables&bit) || (s.sym.info&15)!=1 || !s.sym.size ||
          s.sym.size%16 || s.sym.section>=link.header.shnum ||
          link.sections[s.sym.section].output_section!=KS_EXPORTS ||
          !link.sections[s.sym.section].live)
        return NL_SYMBOL;
      tables|=bit;
    }
  }
  if (tables!=3)
    return NL_SYMBOL;
  for (size_t i=0;i<link.rel_count;i++) {
    auto &r=link.rels[i];
    r.offset+=link.sections[r.value].payload;
    r.value=0;
  }
  LinkRelSort(link.rels.body,link.rel_count);
  for (size_t i=1;i<link.rel_count;i++)
    if (uint64_t(link.rels[i-1].offset)+link.rels[i-1].width>link.rels[i].offset)
      return NL_RELOCATION;
  return NL_OK;
}

static bool KernelValue(const CNativeLink &link,const CKernelLink &kernel,
                        uint32_t index,uint64_t &value)
{
  const auto &s=link.symbols[index];
  if (s.sym.section==0xFFF1) {
    value=s.sym.value;
    return true;
  }
  if (s.sym.section)
    return LinkSymbolOffset(link,index,value) && link.sections[s.sym.section].live;
  const auto definition=KernelDefinition(s.name);
  if (definition<KS_DEFINITION_COUNT) {
    value=kernel.definitions[definition];
    return true;
  }
  value=0;
  return (s.sym.info>>4)==2;
}

static uint8_t *KernelAddress(uint8_t *elf,const CKernelLink &kernel,uint64_t addr,unsigned width)
{
  for (unsigned i=KS_BOOT16;i<=KS_EXPORTS;i++) {
    const auto &s=kernel.output[i];
    if (addr>=s.addr && LinkRange(addr-s.addr,width,s.size))
      return elf+s.offset+addr-s.addr;
  }
  return nullptr;
}

static CNativeLinkError KernelRelocate(CNativeLink &link,const CKernelLink &kernel,
                                      uint8_t *elf)
{
  for (size_t i=1;i<link.symbol_count;i++) {
    const auto &s=link.symbols[i];
    if (s.got==LINK_NONE)
      continue;
    uint64_t value;
    auto *slot=KernelAddress(elf,kernel,s.got,8);
    if (!slot || !KernelValue(link,kernel,i,value))
      return NL_RELOCATION;
    LinkWrite(slot,value,8);
  }
  for (size_t i=0;i<link.rel_count;i++) {
    const auto &r=link.rels[i];
    uint64_t target;
    if (LinkIsGot(r.type))
      target=link.symbols[r.symbol].got;
    else if (!KernelValue(link,kernel,r.symbol,target))
      return NL_RELOCATION;
    auto *where=KernelAddress(elf,kernel,r.offset,r.width);
    if (!where)
      return NL_RELOCATION;
    __int128 value=__int128(target)+r.addend;
    if (r.type==LR_32) {
      if (value<0 || value>UINT32_MAX) return NL_OVERFLOW;
    } else if (r.type!=LR_64) {
      if (r.type!=LR_32S)
        value-=r.offset;
      if (value<INT32_MIN || value>INT32_MAX) return NL_OVERFLOW;
    }
    LinkWrite(where,uint64_t(value),r.width);
  }
  return NL_OK;
}

struct CLinkProgram
{
  uint32_t type,flags;
  uint64_t offset,vaddr,paddr,filesz,memsz,align;
};
static_assert(sizeof(CLinkProgram)==56);

static CNativeLinkError KernelElf(CNativeLink &link,CKernelLink &kernel,
                                uint8_t *&result,size_t &size)
{
  auto &out=kernel.output;
  uint64_t end=sizeof(CLinkHeader)+KS_BSS*sizeof(CLinkProgram);
  uint64_t name_size=1,string_size=1,symbol_count=1,local_count=1;
  for (unsigned i=1;i<KS_COUNT;i++) {
    out[i].name=name_size;
    name_size+=LinkLength(kernel_sections[i])+1;
  }
  auto selected=[&](size_t i) {
    const auto &s=link.symbols[i];
    const bool global=s.sym.info>>4;
    if (!*s.name || !s.sym.section || (global && s.canonical!=i) ||
        (!global && !LinkEqual(s.name,"kernel_exports") &&
         !LinkEqual(s.name,"kernel_native_exports")))
      return false;
    return s.sym.section==0xFFF1 ||
           (s.sym.section<link.header.shnum && link.sections[s.sym.section].live);
  };
  for (size_t i=1;i<link.symbol_count;i++)
    if (selected(i)) {
      if (!LinkAdd(string_size,LinkLength(link.symbols[i].name)+1) ||
          !LinkAdd(symbol_count,1))
        return NL_OVERFLOW;
      if (!(link.symbols[i].sym.info>>4)) local_count++;
    }
  for (const auto *name:kernel_definitions)
    if (!LinkAdd(string_size,LinkLength(name)+1) || !LinkAdd(symbol_count,1))
      return NL_OVERFLOW;
  if (symbol_count>=LINK_LIMIT/sizeof(CLinkSymbol))
    return NL_OVERFLOW;
  out[KS_NAMES].type=out[KS_STRINGS].type=LS_STRTAB;
  out[KS_NAMES].size=name_size;
  out[KS_STRINGS].size=string_size;
  out[KS_NAMES].align=out[KS_STRINGS].align=1;
  auto &table=out[KS_SYMS];
  table.type=LS_SYMTAB;
  table.align=8;
  table.entsize=sizeof(CLinkSymbol);
  table.size=symbol_count*sizeof(CLinkSymbol);
  table.link=KS_STRINGS;
  table.info=local_count;
  for (unsigned i=1;i<KS_COUNT;i++) {
    if (!LinkAlign(end,out[i].align))
      return NL_OVERFLOW;
    out[i].offset=end;
    if (i!=KS_BSS && !LinkAdd(end,out[i].size))
      return NL_OVERFLOW;
  }
  if (!LinkAlign(end,8))
    return NL_OVERFLOW;
  const auto shoff=end;
  if (!LinkAdd(end,sizeof(out)))
    return NL_OVERFLOW;
  auto *elf=NativeLinkAlloc(end,link.heap);
  if (!elf)
    return NL_MEMORY;
  CLinkHeader header{};
  const uint8_t ident[]{0x7F,'E','L','F',2,1,1};
  LinkCopy(header.ident,ident,sizeof(ident));
  header.type=2;
  header.machine=62;
  header.version=1;
  header.entry=KS_BASE+BIN_HEADER_SIZE;
  header.ehsize=sizeof(header);
  header.phoff=sizeof(header);
  header.phentsize=sizeof(CLinkProgram);
  header.phnum=KS_BSS;
  header.shoff=shoff;
  header.shentsize=sizeof(CLinkSection);
  header.shnum=KS_COUNT;
  header.shstrndx=KS_NAMES;
  LinkCopy(elf,&header,sizeof(header));
  for (unsigned i=1;i<=KS_BSS;i++) {
    const auto &s=out[i];
    const CLinkProgram program{1,uint32_t(4|((s.flags&LF_WRITE)?2:0)|
        ((s.flags&LF_EXEC)?1:0)),s.offset,s.addr,s.addr,
        i==KS_BSS?0:s.size,s.size,1};
    LinkCopy(elf+header.phoff+(i-1)*sizeof(program),&program,sizeof(program));
  }
  for (size_t i=1;i<link.header.shnum;i++) {
    const auto &s=link.sections[i];
    if (s.live && s.output_section && s.sh.type==LS_PROGBITS) {
      const auto &dest=out[s.output_section];
      LinkCopy(elf+dest.offset+s.payload-dest.addr,s.source+s.sh.offset,s.sh.size);
    }
  }
  for (unsigned i=1;i<KS_COUNT;i++)
    LinkCopy(elf+out[KS_NAMES].offset+out[i].name,kernel_sections[i],
             LinkLength(kernel_sections[i])+1);
  size_t sym_at=1,str_at=1;
  auto write_symbol=[&](CLinkSymbol sym,const char *name) {
    sym.name=str_at;
    const size_t len=LinkLength(name)+1;
    LinkCopy(elf+out[KS_STRINGS].offset+str_at,name,len);
    str_at+=len;
    LinkCopy(elf+table.offset+sym_at*sizeof(sym),&sym,sizeof(sym));
    sym_at++;
  };
  for (unsigned globals=0;globals<2;globals++)
    for (size_t i=1;i<link.symbol_count;i++)
      if (selected(i) && bool(link.symbols[i].sym.info>>4)==bool(globals)) {
        auto sym=link.symbols[i].sym;
        if (sym.section!=0xFFF1) {
          const auto &s=link.sections[sym.section];
          sym.value+=s.payload;
          sym.section=s.output_section;
        }
        write_symbol(sym,link.symbols[i].name);
      }
  for (size_t i=0;i<KS_DEFINITION_COUNT;i++)
    write_symbol({0,16,0,0xFFF1,kernel.definitions[i],0},kernel_definitions[i]);
  LinkCopy(elf+shoff,out,sizeof(out));
  const auto status=KernelRelocate(link,kernel,elf);
  if (status!=NL_OK) {
    NativeLinkFree(elf);
    return status;
  }
  result=elf;
  size=end;
  return NL_OK;
}

}

extern "C" uint8_t *NativeLinkCpp(const uint8_t *object,size_t object_size,
                                 const char *bindings,size_t bindings_size,
                                 size_t *size,int64_t *error,void *heap)
{
  CNativeLink link;
  link.bytes=object;
  link.size=object_size;
  link.heap=heap;
  uint8_t *result=nullptr;
  size_t length=0;
  auto status=LinkReadSections(link);
  if (status==NL_OK) status=LinkReadSymbols(link);
  if (status==NL_OK) status=LinkReadBindings(link,bindings,bindings_size);
  if (status==NL_OK) status=LinkReadRelocations(link);
  if (status==NL_OK) status=LinkLayout(link);
  if (status==NL_OK) status=LinkImage(link,result,length);
  if (size) *size=length;
  if (error) *error=status;
  return result;
}

extern "C" uint8_t *NativeLinkObjectsCpp(const CNativeLinkObject *objects,size_t count,
                                        const char *bindings,size_t bindings_size,
                                        size_t *size,int64_t *error,void *heap)
{
  if (objects && count==1)
    return NativeLinkCpp(objects[0].body,objects[0].size,bindings,bindings_size,
                         size,error,heap);
  CNativeLink link;
  link.heap=heap;
  uint8_t *result=nullptr;
  size_t length=0;
  auto status=LinkReadObjects(link,objects,count);
  if (status==NL_OK) status=LinkReadBindings(link,bindings,bindings_size);
  if (status==NL_OK) status=LinkReadRelocations(link);
  if (status==NL_OK) status=LinkLayout(link);
  if (status==NL_OK) status=LinkImage(link,result,length);
  if (size) *size=length;
  if (error) *error=status;
  return result;
}

extern "C" uint8_t *NativeKernelLinkCpp(const CNativeLinkObject *objects,size_t count,
                                       uint64_t stamp,size_t *size,int64_t *error,
                                       void *heap)
{
  CNativeLink link;
  link.heap=heap;
  link.fixed_kernel=true;
  CKernelLink kernel;
  uint8_t *result=nullptr;
  size_t length=0;
  auto status=LinkReadObjects(link,objects,count);
  if (status==NL_OK) status=KernelReachable(link);
  if (status==NL_OK) status=KernelLayout(link,kernel,stamp);
  if (status==NL_OK) status=KernelElf(link,kernel,result,length);
  if (size) *size=length;
  if (error) *error=status;
  return result;
}
