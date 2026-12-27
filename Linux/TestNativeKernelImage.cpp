#include "../Compiler/Native/NativeKernelImage.UHPP"
#include "../Kernel/KernelA.UHPP"
#include "../Kernel/KCfgImage.UHPP"
#include "../Kernel/KStart16.UHPP"
#include "BootMedia.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <elf.h>
#include <iostream>
#include <string_view>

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

static void VerifyBootSizes(const Bytes &image,size_t cfg,size_t boot,const std::string &mount)
{
  Check(ReadLE(image,cfg-8,4)==KCFG_EXPR_CAP,"Missing boot expression capability");
  CKCfg c{};
  c.boot_drv_let='T';
  c.home_dir="::/Home";
  auto encode=[&](const std::string &expr,const std::string &devices) {
    auto copy=image;
    c.dsk_cache_size_exp=expr.c_str();
    Check(NativeKernelConfigure(copy.data(),copy.size(),c,devices.c_str()),
          "Could not pack "+expr);
    return Record<CKCfgBoot>(copy,boot);
  };
  auto reject=[&](Bytes copy,const std::string &expr,const std::string &devices) {
    const auto before=copy;
    c.dsk_cache_size_exp=expr.c_str();
    Check(!NativeKernelConfigure(copy.data(),copy.size(),c,devices.c_str()) && copy==before,
          "Accepted or changed an unsupported configuration for "+expr);
  };
  auto read=[](const auto &size,const auto &names,uint64_t pool,uint64_t total) {
    int64_t n=-1;
    auto scale=[&](auto a,auto b,auto limit) {return KCfgScale2Mem(pool,a,b,limit);};
    if (!KCfgReadSize(size,names,scale,[&] {return total;},n)) return int64_t(-1);
    return n;
  };
  struct Case { const char *expr; int64_t result; };
  for (auto [expr,value]:{
       Case{"1||Scale2Mem(1,2)",1},Case{"Scale2Mem(0,1024)+Scale2Mem(8,0,)",262},
       Case{"CeilU64(Scale2Mem(4096,65536)+1,BLK_SIZE)",19968},
       Case{"MinI64(BIOSTotalMem>>20,Scale2Mem(16,2048))",524},
       Case{"Scale2Mem(1024,2048,BIOSTotalMem())",1536},
       Case{"ClampU64(Scale2Mem(-1,13,0),7,BIOSTotalMem)",13},
       Case{"Scale2Mem(Scale2Mem(0,256),BIOSTotalMem>>20,0x40000000)",544},
       Case{"(0<1<BIOSTotalMem<=1<<30) && (0==BIOSTotalMem>>31==0)",1},
       Case{"1<3<Scale2Mem(2,2)",0},Case{"Scale2Mem(8,8)!=7!=8",1},
       Case{"(U64_MAX/BIOSTotalMem)>>32",3},
       Case{"FloorI64(-Scale2Mem(5,5),4)+8",0},
       Case{"AbsI64((BIOSTotalMem>>27)%-3)",2},
       Case{"BCnt(BIOSTotalMem)+Bsf(BIOSTotalMem)+Bsr(BIOSTotalMem)",61},
       Case{"SignI64(-BIOSTotalMem)+SqrU64(Scale2Mem(3,3))",8},
       Case{"EndianU16((~BIOSTotalMem)&2)",512},
       Case{"!BIOSTotalMem^^(Scale2Mem(2,2)|3)",1},
       Case{"(BIOSTotalMem>>29)^1",3},
       Case{"(BIOSTotalMem-BIOSTotalMem)+I32_MAX",INT32_MAX},
       Case{"ToBool(BIOSTotalMem)",1},Case{"ToBool(BIOSTotalMem>>32)",0},
       Case{"(ToI64(Scale2Mem(-3,-3)(U64))>>60)+1",0},
       Case{"Scale2Mem(-3,-3)/2+2",0},
       Case{"Scale2Mem(-3,-3)/(-1)(U8)",3},
       Case{"Scale2Mem(-3,-3)(U8)%7+3",0},
       Case{"Scale2Mem(-3,-3)(U8)>>60>>60",255},
       Case{"Scale2Mem(-3,-3)(U32)<<1>>60",15},
       Case{"(Scale2Mem(-3,-3)(U16)*2)>>60",15},
       Case{"Scale2Mem(-3,-3)(U16)*2>>60",0},
       Case{"((BIOSTotalMem<<30)<<38)>>34",1},
       Case{"(Scale2Mem(-3,-3)(U64)/2)>>61",3},
       Case{"(BIOSTotalMem/8+1)>>27",1},
       Case{"(1*Scale2Mem(-15,-15)(U8))>>60",15},
       Case{"(Scale2Mem(-15,-15)(U16)>>Scale2Mem(2,2))+4",0},
       Case{"(Scale2Mem(-15,-15)>>Scale2Mem(2,2)(U8))+4",0},
       Case{"(Scale2Mem(-15,-15)(U16)>>Scale2Mem(2,2)(I8))>>58",15},
       Case{"Scale2Mem(1,1)-2",-1},Case{"1/(BIOSTotalMem>>31)",-1},
       Case{"I64_MIN/SignI64(-BIOSTotalMem)",-1},Case{"BIOSTotalMem<<1",-1}}) {
    auto b=encode(expr,mount);
    Check(b.cache.min==KCFG_EXPR_SIZE && !b.cache.limit &&
          read(b.cache,b.names,1<<29,1<<30)==value,std::string("Boot calculation differs for ")+expr);
  }

  const std::string expr="Scale2Mem(0,8192,BIOSTotalMem)+BLK_SIZE";
  const auto merged=encode("BIOSTotalMem>>27>>2",mount);
  const auto single=encode("BIOSTotalMem>>29",mount);
  Check(!std::memcmp(&merged,&single,sizeof(single)),"Adjacent constant shifts use extra boot bytes");
  for (const char *bad:{"1(I7)","ToBool()","(1)(U0)","2(U32","3(U8i*)","ToI64(1,2)",
                        "BIOSTotalMem()(F64)","Scale2Mem(4,8)(I128)","1(Booli)"})
    reject(image,bad,mount);
  auto old=image;
  Store<uint32_t>(old,cfg-8,0);
  reject(old,expr,mount);
  Store<uint16_t>(old,cfg+12,sizeof(CKCfgBoot4));
  for (auto version:{0x33474643u,0x32474643u}) {
    Store(old,cfg,version);
    reject(old,expr,mount);
  }
  auto drives=mount;
  constexpr std::string_view blocks="Scale2Mem(2048,0x40000)";
  drives.replace(drives.find(blocks),blocks.size(),"CeilU64(BIOSTotalMem>>18,512)");
  auto b=encode(expr,drives);
  Check(b.devices[0].blocks.limit==b.cache.max+1 &&
        read(b.cache,b.names,1<<28,1<<30)==2560 &&
        read(b.cache,b.names,1<<29,1<<30)==4608 &&
        read(b.devices[0].blocks,b.names,1<<28,1<<29)==2048 &&
        read(b.devices[0].blocks,b.names,1<<28,1<<30)==4096,
        "Cache and RAM disk do not use independent boot sizes");
  reject(old,"1024",drives);
  std::string many="BIOSTotalMem";
  for (unsigned i=0;i<KCFG_NAME_BYTES/2;i++) many+="+BIOSTotalMem";
  reject(image,many,mount);
  auto malformed=[&](CKCfgScaleT<uint64_t> size,CKCfgNames<uint64_t> names) {
    Check(read(size,names,1<<29,1<<30)==-1,"Malformed expression reached the allocator");
  };
  malformed({KCFG_EXPR_SIZE,UINT32_MAX,1},b.names);
  malformed({KCFG_EXPR_SIZE,1,UINT64_MAX},b.names);
  auto bad=b.names;
  bad.paths[b.cache.max]=1;
  malformed(b.cache,bad);
  for (auto op:{0,63,int(CKCfgOp::ADD),int(CKCfgOp::SCALE),int(CKCfgOp::QWORD),
                KCFG_CHAIN|int(CKCfgOp::BIOS),KCFG_UNSIGNED|int(CKCfgOp::BYTE)}) {
    CKCfgNames<uint64_t> code{};
    code.paths[0]=op;
    malformed({KCFG_EXPR_SIZE,1,0},code);
  }
  CKCfgNames<uint64_t> code{};
  code.paths[0]=code.paths[1]=char(CKCfgOp::BIOS);
  malformed({KCFG_EXPR_SIZE,2,0},code);
  std::memset(code.paths,int(CKCfgOp::BIOS),2*KCFG_EXPR_DEPTH+1);
  malformed({KCFG_EXPR_SIZE,2*KCFG_EXPR_DEPTH+1,0},code);
  std::cout<<"Verified memory-dependent cache and RAM sizes, older kernels and malformed records\n";
}

// The guest runs the compiler. Here a six-byte return instruction makes
// the address, size and padding of each slot independent of the toolchain.
static void VerifyBootCode(const Bytes &image,size_t cfg,size_t boot,CKCfg c,std::string mount)
{
  using Size=CKCfgScaleT<uint64_t>;
  Check(ReadLE(image,cfg-12,4)==KCFG_CODE_CAP,"Missing HolyC boot function capability");
  static unsigned compiled,called;
  compiled=called=0;
  CKCfgLookup lookup{};
  lookup.compile=[](const CKCfgLookup &target,const char *&p,char *dst,size_t left,
                    uint32_t addr)->size_t {
    compiled++;
    if (std::strncmp(p,"42.0",4) || left<6) return 0;
    Check(target.kernel && !(addr&15),"Invalid boot expression address");
    p+=4;
    dst[0]=char(0xB8);
    std::memcpy(dst+1,&addr,4);
    dst[5]=char(0xC3);
    return 6;
  };
  const auto at=mount.find("Scale2Mem(2048,0x40000)");
  mount.replace(at,std::strlen("Scale2Mem(2048,0x40000)"),"42.0");
  c.dsk_cache_size_exp="42.0";
  auto pack=[&](Bytes &copy) {
    return NativeKernelConfigure(copy.data(),copy.size(),c,mount.c_str(),&lookup);
  };
  for (auto offset:{12,8}) {
    auto old=image;
    Store(old,cfg-offset,uint32_t{0});
    const auto before=old;
    Check(!pack(old) && old==before && !compiled,"Compiled code for an older loader");
  }
  auto next=image;
  Check(pack(next) && compiled==2,"Missing compiled sizes");
  const auto b=Record<CKCfgBoot>(next,boot);
  const auto base=BOOT_RAM_BASE+boot+offsetof(CKCfgBoot,names);
  auto read=[&](Size size,int64_t &n,uint64_t (*run)(const uint8_t *)) {
    return KCfgReadSize(size,b.names,[](auto,auto,auto) {return 0;},[] {return 0;},n,run);
  };
  auto run=[](const uint8_t *p)->uint64_t {
    called++;
    Check(p[0]==0xB8 && p[5]==0xC3,"Boot function moved");
    uint32_t value;
    std::memcpy(&value,p+1,4);
    return value;
  };
  int64_t n=-1;
  for (auto size:{b.cache,b.devices[0].blocks}) {
    Check(size.min==KCFG_CODE_SIZE && size.max==6 && !((size.limit+base)&15) &&
          !read(size,n,nullptr) && read(size,n,run) && uint64_t(n)==size.limit+base,
          "Compiled boot function extent or link address differs");
  }
  Check(b.cache.limit<16 && b.devices[0].blocks.limit==b.cache.limit+16,
        "Boot function slots overlap or leave unexpected gaps");
  for (auto size:{Size{KCFG_CODE_SIZE,0,0},Size{KCFG_CODE_SIZE,6,UINT64_MAX},
                 Size{KCFG_CODE_SIZE,6,KCFG_NAME_BYTES-5},Size{KCFG_CODE_SIZE,UINT32_MAX,0}})
    Check(!read(size,n,run) && called==2,"Malformed function reached the dispatcher");
  Check(!read(b.cache,n,[](const uint8_t *) {return uint64_t{INT32_MAX}+1;}) &&
        !read(b.cache,n,[](const uint8_t *) {return UINT64_MAX;}),
        "Invalid boot result reached the allocator");
  std::cout<<"Verified HolyC boot slots, alignment, results and old loader rejection\n";
}

static void VerifyMountDoc(const Bytes &image,size_t cfg,size_t boot,CKCfg c,std::string mount)
{
  Check(ReadLE(image,cfg-16,4)==KCFG_MOUNT_CAP,"Missing mount document capability");
  static unsigned calls;
  calls=0;
  CKCfgLookup lookup{};
  lookup.mount=[](const CKCfgLookup &target,const char *doc,char *dst,size_t left,
                  uint32_t addr)->size_t {
    calls++;
    Check(target.kernel && !(addr&15) && addr+left==target.names_addr+KCFG_NAME_BYTES,
          "Incorrect mount function address or capacity");
    if (!std::strcmp(doc,"bad")) return 0;
    if (!std::strcmp(doc,"huge")) return left+1;
    Check(!std::strncmp(doc,"bd=",3) && std::strstr(doc,"if (i)"),
          "Compiled only the suffix of a mount document");
    std::memcpy(dst,&addr,4);
    return 4;
  };
  c.dsk_cache_size_exp="Scale2Mem(0,1024)+512";
  auto pack=[&](Bytes &b,const char *text) {
    return NativeKernelConfigure(b.data(),b.size(),c,text,&lookup);
  };
  auto copy=image;
  Check(pack(copy,mount.c_str()) && !calls,"Compiled a plain Mount2 document");
  const auto before=Record<CKCfgBoot>(copy,boot);
  mount+="if (i) bd->unit=0;";
  for (auto offset:{16,12,8}) {
    auto old=image;
    Store(old,cfg-offset,uint32_t{0});
    const auto original=old;
    Check(!pack(old,mount.c_str()) && old==original && !calls,"Compiled for an old loader");
  }
  const auto saved=copy;
  Check(!pack(copy,"bad") && copy==saved && !pack(copy,"huge") && copy==saved &&
        calls==2,"A rejected mount document changed the kernel");
  Check(pack(copy,mount.c_str()) && calls==3,"Mount document missing");
  auto b=Record<CKCfgBoot>(copy,boot);
  const auto &s=b.devices[0].blocks;
  const auto *p=KCfgBootCode(s,b.names);
  Check(b.devices[0].let==KCFG_MOUNT_DOC && !b.devices[1].let && p && s.max==4 &&
        ReadLE(copy,boot+offsetof(CKCfgBoot,names)+s.limit,4)==
            BOOT_RAM_BASE+boot+offsetof(CKCfgBoot,names)+s.limit &&
        b.cache.min==KCFG_EXPR_SIZE && b.cache.limit+b.cache.max<s.limit &&
        !std::memcmp(&b.cache,&before.cache,sizeof(b.cache)) &&
        !std::memcmp(&b.names,&before.names,b.cache.limit+b.cache.max+1),
        "Old devices survived or the mount document overwrote the cache program");
  std::cout<<"Verified complete mount documents, cache offsets and rejected replacements\n";
}

// Supply definitions without a guest dictionary. The live class and
// symbol callbacks are exercised by KCfgLayoutPack.HC in the guest.
static const char *BootDefine(const char *name)
{
  const std::string_view id=name;
  if (id=="BLOCKS") return "2+3";
  if (id=="ALLOC") return "4*BLOCKS";
  if (id=="SEG") return "CFile.de";
  if (id=="LEN") return "size";
  if (id=="POS") return "SEG.LEN";
  if (id=="BYTE") return "U8";
  if (id=="BIOS_MB") return "(BIOSTotalMem>>20)";
  if (id=="ORDER") return "/* preserve priority */ + 2*";
  if (id=="EMPTY") return "";
  if (id=="FIRST") return "1+SECOND";
  if (id=="SECOND") return "FIRST";
  if (id=="TAIL") return "2;X()";
  if (id=="BAD") return "/* unterminated";
  if (id=="BASE") return "0x1F7-ATAR0_CMD";
  if (id=="ALIGN") return "CeilU64";
  if (id=="ARGS") return "(513,BLK_SIZE)";
  if (id=="FILE_TYPE") return "CFile";
  if (id=="MEMBERS") return ".de.LEN";
  return nullptr;
}

static void VerifyBootDefines(const Bytes &image,CKCfg c,std::string mount)
{
  const CKCfgLookup lookup{nullptr,BootDefine};
  const auto at=mount.find("Scale2Mem(2048,0x40000)");
  Check(at!=std::string::npos,"Missing RAM block expression");
  auto pack=[&](const char *cache,const char *blocks,const CKCfgLookup *table,bool good) {
    auto next=image;
    auto code=mount;
    code.replace(at,std::strlen("Scale2Mem(2048,0x40000)"),blocks);
    c.dsk_cache_size_exp=cache;
    const bool ok=NativeKernelConfigure(next.data(),next.size(),c,code.c_str(),table);
    Check(ok==good && (good || next==image),
          std::string("Unexpected kernel change for ")+cache+" and "+blocks);
    return next;
  };
  auto same=[&](const char *a,const char *b,const char *x,const char *y) {
    Check(pack(a,b,&lookup,true)==pack(x,y,nullptr,true),
          std::string("Expanded kernel bytes differ for ")+a+" and "+b);
  };
  same("ALLOC*512","2048+ALLOC","4*2+3*512","2048+4*2+3");
  same("EMPTY 100 ORDER 3","2048+/* FIRST */'A'","106","2113");
  same("sizeof(BYTE*)+POS","4096+sizeof(SEG.LEN)","112","4104");
  same("ALIGN ARGS","4096+FILE_TYPE MEMBERS","1024","4200");
  same("sizeof(FILE_TYPE MEMBERS)","ALIGN (2047,BLK_SIZE)","8","2048");
  // BASE contributes two operations after the memory query. Folding
  // it to 496 would change the bytecode even with the same final sum.
  same("BIOS_MB+BASE","4096+BIOS_MB","(BIOSTotalMem>>20)+0x1F7-7",
       "4096+(BIOSTotalMem>>20)");
  for (auto *bad:{"FIRST","SECOND","TAIL","BAD","EMPTY","ALLOC / 0","SEG.typo"}) {
    pack(bad,"2048",&lookup,false);
    pack("512",bad,&lookup,false);
  }
  pack("ALLOC","2048",nullptr,false);
  std::cout<<"Verified boot definitions, expansion order and unchanged rejected images\n";
}

static void VerifyConfig(const Bytes &image)
{
  constexpr const char *dvd=
      "bd=BlkDevNextFreeSlot('T',5);bd->unit=0;\nGetBaseUnit(bd);\n"
      "BlkDevAdd(bd,-9223372036854775808,0,1);\n";
  constexpr const char *ram=
      "bd=BlkDevNextFreeSlot('B',1);bd->unit=0;\nbd->RAM_dsk=0;\n"
      "bd->max_blk=(Scale2Mem(2048,0x40000))-1;\n"
      "bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n"
      "BlkDevAdd(bd,-9223372036854775808,0,0);\n";
  constexpr const char *hd=
      "bd=BlkDevNextFreeSlot('D',2);bd->unit=1;\n"
      "bd->base0=0x1F0;bd->base1=0x3F4;\nBlkDevAdd(bd,3,0,0);\n";
  const auto cfg=BIN_HEADER_SIZE+3+ReadLE(image,BIN_HEADER_SIZE+1,2)-16;
  const auto boot=ReadLE(image,cfg+4,4)-BOOT_RAM_BASE;
  const auto init=ReadLE(image,cfg+8,4)-BOOT_RAM_BASE;
  auto configured=image;
  CKCfg c{};
  c.boot_drv_let='T';
  c.home_dir="::/Home";
  c.dsk_cache_size_exp="Scale2Mem(0x80000,0x8000000)";
  const auto standard=std::string(ram)+dvd+CH_CURSOR;
  VerifyBootSizes(image,cfg,boot,standard);
  VerifyBootCode(image,cfg,boot,c,standard);
  VerifyMountDoc(image,cfg,boot,c,standard);
  VerifyBootDefines(image,c,standard);
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,standard.c_str()),
        "Could not configure DVD");
  auto b=Record<CKCfgBoot>(configured,boot);
  Check(b.cache.min==0x80000 && b.cache.max==0x8000000 && b.cache.limit==0x80000000 &&
        b.first_hd_drv_let=='C' && b.first_dvd_drv_let=='T' && !b.mount_primary_hd &&
        b.devices[0].type==BDT_RAM && b.devices[0].let=='B' && !b.devices[0].ram_addr &&
        b.devices[0].blocks.min==2048 && b.devices[0].blocks.max==0x40000 &&
        b.devices[1].type==BDT_ATAPI && b.devices[1].let=='T' &&
        b.devices[1].make_free && !b.devices[1].ports.base0 &&
        b.devices[1].prt_num==INT64_MIN && !b.devices[2].let,"DVD config differs");
  c.boot_drv_let='D';
  c.home_dir="D:/Account";
  c.dsk_cache_size_exp="Scale2Mem(1, 128, 0x10000000)";
  c.mem_init_val=0;
  c.heap_init_val=255;
  c.var_init_val=0x55;
  c.mount_ide_auto_hd_let='E';
  c.mount_ide_auto_cd_let='V';
  for (auto &flag:c.opts) flag=1;
  c.opts[CFG_DBG_DISTRO]=0;
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,hd),
        "Could not reconfigure disk");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.cache.min==1 && b.cache.max==128 && b.cache.limit==0x10000000 &&
        b.first_hd_drv_let=='E' && b.first_dvd_drv_let=='V' && b.mount_ide_auto &&
        !std::strcmp(b.home_dir,c.home_dir) && b.no_mp && b.dont_probe &&
        b.devices[0].ports.base0==0x1F0 && b.devices[0].ports.base1==0x3F4 &&
        b.devices[0].unit==1 && b.devices[0].prt_num==3 && !b.devices[1].let &&
        configured.at(cfg+15)==1 && ReadLE(configured,init,7)==0x015501FF010001,
        "Disk configuration differs");
  const auto patch=ReadLE(image,offsetof(CBinFile,patch_table_offset),8);
  Check(std::equal(image.begin()+patch,image.end(),configured.begin()+patch),
        "Configuration changed kernel exports");
  auto reject=[&](Bytes input,const std::string &mount) {
    const auto before=input;
    Check(!NativeKernelConfigure(input.data(),input.size(),c,mount.c_str()) &&
          input==before,"Invalid configuration modified the image");
  };
  // OSInstall.HC uses the same ATA mount for both destinations.
  auto ata=[](char first,int64_t part) {
    return std::string("bd=BlkDevNextFreeSlot('")+first+"',2);bd->unit=0;\n"
        "bd->base0=0x1F0;bd->base1=0x3F4;\nBlkDevAdd(bd,"+std::to_string(part)+",0,0);\n";
  };
  for (int64_t part:{INT64_MIN,int64_t(-1),int64_t(1),int64_t(3)}) {
    auto copy=image;
    Check(NativeKernelConfigure(copy.data(),copy.size(),c,ata('C',part).c_str()),
          "Rejected boot from a later ATA partition");
    auto table=Record<CKCfgBoot>(copy,boot);
    Check(table.boot_drv_let=='D' && table.devices[0].let=='C' &&
          table.devices[0].prt_num==part && !table.devices[1].let,
          "Changed the ATA mount while configuring drive D");
  }
  reject(image,ata('C',0));
  reject(image,ata('E',INT64_MIN));
  reject(image,dvd);
  reject(image,std::string(hd)+"Extra();");
  auto ports=[&](const std::string &command,const std::string &control) {
    std::string mount=hd;
    mount.replace(mount.find("0x3F4"),5,control);
    return mount.replace(mount.find("0x1F0"),5,command);
  };
  auto check_ports=[&](const std::string &mount,uint16_t base0,uint16_t base1) {
    auto copy=image;
    Check(NativeKernelConfigure(copy.data(),copy.size(),c,mount.c_str()),
          "Failed to pack ATA ports in "+mount);
    const auto d=Record<CKCfgBoot>(copy,boot).devices[0];
    Check(d.let=='D' && d.type==BDT_ATA && d.unit==1 && d.prt_num==3 &&
          d.ports.base0==base0 && d.ports.base1==base1,"ATA ports differ for "+mount);
    if (base0==0x1F0 && base1==0x3F4)
      Check(copy==configured,"Expression and literal ATA images differ");
  };
  check_ports(ports("0x1F7-ATAR0_CMD","0x3F6-ATAR1_CTRL"),0x1F0,0x3F4);
  check_ports(ports("0x1E0+16","0x400-12"),0x1F0,0x3F4);
  check_ports(ports("0x1F0 /* master */","0x400-sizeof(CATARep.irq)-4"),0x1F0,0x3F4);
  check_ports(ports("U16_MAX-ATAR0_STAT","U16_MAX-ATAR1_CTRL"),0xFFF8,0xFFFD);
  for (const char *bad:{"","0x10000","U16_MAX-6","1-1","-1","1/0","0x1F0;Extra()",
                        "Scale2Mem(10,20)","ATAR0_CMD2","ATAR0_REASON","ATAR0_ CMD"})
    reject(image,ports(bad,"0x3F4"));
  for (const char *bad:{"","0x10000","U16_MAX-1","2-2","-1","1%0","0x3F4;Extra()",
                        "ATAR1_DATA","ATA_SET_MAX_EXT2","ATA_FLUSH","CATARep.missing"})
    reject(image,ports("0x1F0",bad));
  std::cout<<"Verified ATA port arithmetic, register bounds and unchanged literal images\n";
  std::string many;
  for (unsigned i=0;i<=KCFG_DEVICE_SLOTS;i++) many+=hd;
  reject(image,many);
  auto corrupt=image;
  Store<uint32_t>(corrupt,cfg+4,BOOT_RAM_BASE+patch);
  reject(corrupt,hd);
  corrupt=image;
  Store<uint32_t>(corrupt,cfg+8,BOOT_RAM_BASE+boot);
  reject(corrupt,hd);
  corrupt=image;
  corrupt[cfg]^=8;
  reject(corrupt,hd);
  for (const char *expr:{"","4294967296","-1","Scale2Mem(-1,1)","Scale2Mem(1,,0)",
                         "Scale2Mem(,1)","Scale2Mem(1,2,,)","(Scale2Mem(1,2)",
                         "Scale2Mem(1,2,3,4)","Scale2Mem(I32_MAX+1,2)",
                         "RoundI64(I64_MIN,-1)","CeilU64(7,0)","FloorI64(3,0)",
                         "RoundU64(2,1)","MinI64(1)","AbsI64(1,2)","SqrI64()",
                         "ClampI64(0,1,)","MaxI64(0,1/0)","Min U64(1,2)",
                         "Bsf()","Bsf(0)","Bsr(0)","Bsr(1,2)","BCnt(1/0)",
                         "EndianU16()","EndianU32(1,)","EndianU64(0)","BsfU64(1)",
                         "FAT32_ENTRIES_BITS2","MEM_E820_ENTRIES_NUM()","BOOT_RAM_LIMIt",
                         "CKernel.gdt_align","CKernel.start.base","CKernel.mem_E820.base.len",
                         "sizeof(CKernel.sys_gdt.tr[0])","offset(CKernel.sys_gdt_ptr.missing)",
                         "1/0","1%(2-2)","(1<<63)/-1","1+","2--1","1<","(3","0x",
                         "1=1","1!2","1< =2","1<==2","1<<<2","1!==2","1<>2",
                         "1&&&0","2|||3","1^ ^2","0||1/0","1&&1%0","0^^1/0",
                         "1||1/0","0&&1/0","2<1<1/0","1||0&&1/0","1<2<1/0",
                         "1||","0&&()","1||bogus","0&&1+","1>2>+",
                         "1||0b2","0&&1;Foo()","1||Scale2Mem(1,)",
                         "BIOSTotalMem(1)","BIOSTotalMem/0","FloorI64(BIOSTotalMem,0)",
                         "0b","0B102","1b02","0x10000000000000000","++2","1++2",
                         "I 8_MAX","U64_ MAX","U7_MIN","BLK_SIZE_BITS2","BLK_size",
                         "sizeof()","sizeof(F32)","sizeof(U128)","sizeof(U8","sizeofU8",
                         "sizeof((U16)","sizeof(CFAT32DirEntryBad)","sizeof(U8+1)",
                         "sizeof(U 8)","sizeof(I16 i)","sizeof(U8*)0","sizeof Foo*",
                         "offset()","offset(CFile)","offset(U8)","offset(CFile.de*)",
                         "offset(CFile.de.)","offset(CFile.de..size)","offset(CFile.missing)",
                         "offset(CFile.de.siz)","offset(CFile.de.size2)","offset(CFile.de.size.foo)",
                         "offsetCFile.de","CFile","CFile.de[0]","sizeof(CDirEntry.Start)",
                         "sizeof(CFile.de.name.no)","sizeof(CFile.bad*)","CDIR_SIZE_BAD",
                         "1/*open","2/*outside/*inside*/","12/*x*/34","1//end",
                         "'","'A","'123456789'&255","'1234567\\''&255","'\\",
                         "U64_MAX","I64_MIN","I64_MIN/-1","!","MEM_PAG_BITS()",
                         "1;Foo()","Scale2Mem(1,-1,3)"}) {
    c.dsk_cache_size_exp=expr;
    reject(image,hd);
  }
  c.dsk_cache_size_exp="0";
  c.opts[CFG_DBG_DISTRO]=1;
  reject(image,hd);
  c={};
  c.boot_drv_let='T';
  c.home_dir="::/Home";
  c.dsk_cache_size_exp="Scale2Mem(1+2, (0x10+1)*1024, 4*1024*1024*1024)";
  reject(image,ram);
  auto optical=[](const std::string &command,const std::string &control) {
    return "bd=BlkDevNextFreeSlot('T',5);bd->unit=0;bd->base0="+command+
           ";bd->base1="+control+";BlkDevAdd(bd,-9223372036854775808,0,0);";
  };
  auto disc=image;
  Check(NativeKernelConfigure(disc.data(),disc.size(),c,optical("0x177-ATAR0_STAT","0").c_str()),
        "Could not configure the secondary master");
  auto optical_dev=Record<CKCfgBoot>(disc,boot).devices[0];
  Check(optical_dev.let=='T' && optical_dev.type==BDT_ATAPI && !optical_dev.make_free &&
        optical_dev.ports.base0==0x170 && !optical_dev.ports.base1,
        "Explicit ATAPI port selected automatic detection");
  Check(NativeKernelConfigure(disc.data(),disc.size(),c,optical("0x170","U16_MAX").c_str()) &&
        Record<CKCfgBoot>(disc,boot).devices[0].ports.base1==UINT16_MAX,
        "ATAPI control field lost its high bits");
  reject(image,optical("0x170-0x170","0"));
  reject(image,optical("0xFFF8+1","0"));
  reject(image,optical("0x170","U16_MAX+1"));
  c.opts[CFG_MOUNT_IDE_AUTO]=1;
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,ram),
        "Automatic DVD lookup failed");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.cache.min==3 && b.cache.max==17408 &&
        b.cache.limit==0x100000000 && !b.devices[1].let,"Wide cache limit differs");
  reject(image,"");
  auto legacy=image;
  Store<uint32_t>(legacy,cfg,0x31474643);
  Store<uint16_t>(legacy,cfg+12,sizeof(CKCfgBoot1));
  Store(legacy,boot,CKCfgBoot1{});
  reject(legacy,ram);
  auto addressed=[&](const char *expr) {
    auto mount=standard;
    return mount.replace(mount.find("RAM_dsk=0")+8,1,expr);
  };
  constexpr struct { const char *expression; uint32_t bytes; } literals[]{
    {"ATA_NOP==0 && ATA_DEV_RST==8 && ATA_PACKET==0xA0 && ATA_ID_DEV==0xEC",1},
    {"ATA_READ_NATIVE_MAX==0xF8 && ATA_READ_NATIVE_MAX_EXT==0x27",1},
    {"ATA_SET_MAX==0xF9 && ATA_SET_MAX_EXT==0x37",1},
    {"ATA_READ_MULTI==0xC4 && ATA_READ_MULTI_EXT==0x29",1},
    {"ATA_WRITE_MULTI==0xC5 && ATA_WRITE_MULTI_EXT==0x39",1},
    {"ATAS_ERR==1 && ATAS_DRQ==8 && ATAS_DF==32 && ATAS_DRDY==64 && ATAS_BSY==128",1},
    {"ATAR0_DATA==0 && ATAR0_FEAT==1 && ATAR0_NSECT==2 && ATAR0_SECT==3",1},
    {"ATAR0_LCYL==4 && ATAR0_HCYL==5 && ATAR0_SEL==6 && ATAR0_STAT==7",1},
    {"ATAR0_CMD==7 && ATAR1_CTRL==2",1},
    {"sizeof(CATARep)==56 && CATARep.next==0 && CATARep.num==8 && CATARep.type==16",1},
    {"CATARep.base0==24 && CATARep.base1==32 && CATARep.unit==40 && CATARep.irq==48",1},
    {"Bsf(0)==-1 && Bsr(0)==-1",1},{"Bsf(I64_MIN)",63},{"Bsr(-1)",63},
    {"0x1FE(U8)",510},{"0x80(I8)",128},{"0x1FE(Bool)",510},
    {"(-1)(U8)>>60",15},{"((-1)(I8)>>60)+1",0},{"(-1)(I32)(U32)>>60",15},
    {"((-1)(U16)(I16)>>60)+1",0},{"((-1)(Bool)>>60)+1",0},
    {"ToBool(0x100)",1},{"ToBool(0)",0},{"(ToI64(U64_MAX)>>60)+1",0},
    {"(-3)(U8)%7",6},{"(-3)/2+1",0},{"((-3)(U8)/2)>>61",3},
    {"(((-1)(U8)<<2)>>60)+1",0},{"(-1)(U32)>0 && (-1)(I32)<0",1},
    {"(-1)( /* comment */ U16i )>>60",15},{"(-1)(I64i)(U8i)>>60",15},
    {"Bsf(0xC0)",6},{"Bsr(0xC0)",7},{"BCnt(-1)",64},{"BCnt(0)",0},
    {"BCnt(0x0123456789ABCDEF)",32},{"BCnt(~(1<<63))",63},
    {"EndianU16(0x123456)",0x5634},{"EndianU32(0x123456789A)==0x9A785634",1},
    {"EndianI64(0x0102030405060708)==0x0807060504030201",1},
    {"EndianI64(128)>>63==-1",1},{"Bsf(EndianU32(1))",24},
    {"FAT32_ENTRIES_PER_BLK",16},{"FAT32_ENTRIES_BITS",4},{"Bsf(BLK_SIZE)",9},
    {"DRVS_NUM+BLKDEVS_NUM",52},{"INVALID_CLUS<0",1},
    {"Bsr(MEM_FREE_PAG_HASH_SIZE)+1",9},{"MEM_HEAP_HASH_SIZE",1024},
    {"MEM_EXTRA_HASH2_PAGS",2},{"MEM_MIN_MEG",512},{"MEM_E820_ENTRIES_NUM",48},
    {"BOOT_RAM_LIMIT-BOOT_RAM_BASE",0x8F400},{"BOOT_STK_SIZE",512},
    {"MP_PROCESSORS_NUM",128},{"AOT_BIN_BLK_BITS",16},{"AOT_BIN_BLK_SIZE",65536},
    {"sizeof(CKernel)",5280},{"offset(CKernel.start)",60},{"sizeof(CKernel.start)",0},
    {"CKernel.boot_base==CKernel.start",1},{"CKernel.compile_time.date",56},
    {"CKernel.h.file_size",24},{"sizeof(CKernel.mem_E820)",960},{"sizeof(CMemE820)",20},
    {"CKernel.mem_E820.type",84},{"sizeof(CKernel.mem_E820.pad)",3},
    {"CKernel.mem_physical_space",1028},{"sizeof(CGDT)",4224},{"sizeof(CGDTEntry)",16},
    {"sizeof(CKernel.sys_gdt.tr)",2048},{"CKernel.sys_gdt.tr_ring3.hi",3240},
    {"sizeof(CSysLimitBase)",10},{"CKernel.sys_gdt_ptr.base",1038},
    {"sizeof(CAP16BitInit)",14},{"CAP16BitInit.ap_gdt_ptr.base",6},
    {"sizeof(CPatchTableAbsAddr)",10},{"CPatchTableAbsAddr.abs_addres",6},
    {"sizeof(CPatchTableAbsAddr.abs_addres)",4},
    {"CeilI64(513,BLK_SIZE)",1024},{"-CeilI64(-1,4)",4},
    {"-FloorI64(-5,4)",8},{"-RoundI64(-5,4)",4},{"RoundI64(7,4)",4},
    {"CeilU64(U64_MAX,4)",0},{"FloorU64(-1,2)>>63",1},
    {"FloorU64(1025,BLK_SIZE)",1024},{"AbsI64(-33)",33},
    {"SignI64(-5)+SignI64(5)+SignI64(0)",0},{"SqrI64(-3)",9},{"SqrU64(-1)",1},
    {"MaxI64(-1,2)",2},{"-MinI64(-1,2)",1},{"MinU64(-1,2)",2},
    {"MaxU64(-1,2)>>63",1},{"ClampU64(-1,3,7)",7},{"ClampI64(-1,3,7)",3},
    {"ClampI64(0,7,3)",3},{"(MaxI64(1,2)+1)*BLK_SIZE",1536},
    {"Scale2Mem(1,2,0)",2},{"Scale2Mem(1,3,-1)",3},{"Scale2Mem(1,2,1<<63)",2},
    {"sizeof U8 + sizeof((I16)) + sizeof(U32i) + sizeof(I64)",15},
    {"sizeof(Bool)+sizeof(I0)+sizeof(U0i)+sizeof(F64i)",9},
    {"sizeof(CFile **)+sizeof U0 * +sizeof(U8*)",24},
    {"sizeof(CMasterBoot)/sizeof(CMBRPrt)",32},
    {"sizeof(CRedSeaBoot)+sizeof(CFAT32Boot)+sizeof(CFAT32FileInfoSect)",1536},
    {"sizeof(CFAT32DirEntry)+sizeof(CFAT32DirEntryLong)+sizeof(CBinFile)",96},
    {"sizeof(CBlkDev)+sizeof(CDrv)+sizeof(CDirEntry)+sizeof(CFile)",564},
    {"sizeof(CDirEntry)-offset(CDirEntry.start)",64},{"CDIR_SIZE+CDIR_FILENAME_LEN",102},
    {"sizeof(CDirEntry.start)",0},{"sizeof(CFile.de.name)",38},
    {"offset((CFile.de.datetime.date))",116},{"CFile.de.size",104},
    {"offset /* nested */ CFile . de /* x */ . start",56},
    {"sizeof(CFile.de.name **)",8},{"sizeof(CFile.de.datetime.time)",4},
    {"offset(CBinFile.patch_table_offset)+sizeof(CBinFile.file_size)",24},
    {"sizeof(CMasterBoot.p)",64},{"offset(CMasterBoot.p.type)",450},
    {"offset(CRedSeaBoot.signature2)+sizeof(CRedSeaBoot.signature2)",512},
    {"CFAT32Boot.signature-CFAT32Boot.code",420},{"sizeof(CFAT32Boot.vol_name)",11},
    {"offset(CFAT32FileInfoSect.signature3)",508},{"sizeof(CFAT32DirEntry.name)",11},
    {"sizeof(CFAT32DirEntryLong.name2)",12},{"offset(CFAT32DirEntryLong.name3)",28},
    {"sizeof(CBlkDev.pad)+sizeof(CDrv.bd)",10},{"offset(CDrv.fat32_local_time_offset.date)",92},
    {"CBlkDev.max_blk + sizeof(CBlkDev.max_blk)",68},{"CDate.date",4},
    {"sizeof/*sector*/ (CRedSeaBoot)/*a/*b*/c*/ / // pages\n 2",256},
    {"'T'-'A'+1",20},{"''",0},{"'AB'",0x4241},{"'A\\0B'",0x420041},
    {R"('\n\r\t')",0x090D0A},{R"('\'\"\\')",0x5C2227},
    {R"('\x4G')",0x4704},{R"('\X41\x62')",0x6241},{R"('\q')",0x715C},
    {R"('$$\d')",0x2424},{"'12345678'>>32",0x38373635},
    {R"('1234567\xFF'>>63)",1},{R"('1234567\'>>56)",0x27},
    {"0B101 + 0b11",8},{"1b01 + 1xFF",516},{"!OFF + !!ON + !NULL",3},
    {"~~+BLK_SIZE",512},{"DVD_BLK_SIZE >> BLK_SIZE_BITS",4},
    {"MEM_PAG_SIZE << MEM_PAG_BITS",262144},{"MEM_DFT_STK + STR_LEN",262288},
    {"U64_MAX & U16_MAX",65535},{"I8_MAX - I8_MIN",255},
    {"I64_MIN + 0x8000000000000001",1},{"0xFFFFFFFFFFFFFFFF + TRUE",0},
    {"U32_MAX & I32_MAX",2147483647},{"!FALSE * (U8_MAX + 1)",256},
    {"0<2<2",0},{"4>3>=3",1},{"-1<0<=1",1},{"4==4==4",1},
    {"1<2==2",1},{"1==2<3",1},{"2!=2!=3",0},{"0<U64_MAX",1},
    {"0<I64_MIN",0},{"0<~0",0},{"U64_MAX>>63",1},{"-1<U64_MAX",0},
    {"(I64_MIN>>63)+1",0},{"0<-U64_MAX",1},{"0<1<<63",0},
    {"U64_MAX%4",3},{"U64_MAX/2==I64_MAX",1},{"0x8000000000000000/-1",0},
    {"(U64_MAX-1)>>63",1},{"0<-1",0},{"(I64_MIN+1)%3+1",0},
    {"2^^4",0},{"0^^3",1},{"3||2^^1",1},{"1^^2&&0",1},
    {"1||0",1},{"0&&1",0},{"2<1<0",0},{"2+3>1<<2",1},
    {"(0<2)<2",1},{"0<2<2<3||5",1},{"1||0&&0",1},
    {"3>2>1>0",1},{"1<2>3<4",0},{"2!=3==3",1},{"1==1&&0||7",1},
    {"(0<BLK_SIZE<=DVD_BLK_SIZE)*MEM_PAG_SIZE",512},
    {"(I64_MIN<=-1<0 && 0<I64_MAX)<<BLK_SIZE_BITS",512}
  };
  for (auto [expr,bytes]:literals) {
    c.dsk_cache_size_exp=expr;
    Check(NativeKernelConfigure(configured.data(),configured.size(),c,standard.c_str()) &&
          Record<CKCfgBoot>(configured,boot).cache.min==bytes &&
          Record<CKCfgBoot>(configured,boot).cache.max==bytes,
          std::string("Cache expression differs for ")+expr);
  }
  for (unsigned i=0;i<64;i++) {
    const auto bit="1<<"+std::to_string(i);
    const auto expr="Bsf("+bit+")=="+std::to_string(i)+" && Bsr("+bit+")=="+
                    std::to_string(i)+" && BCnt("+bit+")==1 && BCnt(~("+bit+"))==63";
    CKCfgInput in{expr.c_str()};
    uint64_t result;
    Check(in.Integer(result) && !*in.p && result==1,"Bit expression differs for "+bit);
  }
  c.dsk_cache_size_exp="Scale2Mem(1<<Bsf(0x20000),AOT_BIN_BLK_SIZE,1)";
  auto drives=addressed("1<<DRVS_NUM");
  constexpr std::string_view blocks="Scale2Mem(2048,0x40000)";
  drives.replace(drives.find(blocks),blocks.size(),"BCnt(255)*sizeof(CKernel.sys_gdt.tr)/8");
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,drives.c_str()),
        "Could not pack bit and boot record expressions");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.cache.min==0x20000 && b.cache.max==65536 && b.cache.limit==1 &&
        b.devices[0].ram_addr==0x4000000 && b.devices[0].blocks.min==2048 &&
        b.devices[0].blocks.max==2048,"Packed cache range or RAM geometry differs");
  std::cout<<"Verified bit scans and counts at all 64 positions and packed RAM geometry\n";
  c.dsk_cache_size_exp="((Scale2Mem(CeilU64(MaxI64(1,4095),BLK_SIZE),2048, /*default*/ )))";
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,standard.c_str()),
        "Could not pack descending Scale2Mem");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.cache.min==4096 && b.cache.max==2048 && b.cache.limit==0x80000000,
        "Scale2Mem changed the bounds or default limit");
  auto empty_ram=standard;
  empty_ram.replace(empty_ram.find("0x40000"),7,"0");
  reject(image,empty_ram);
  c.dsk_cache_size_exp="Scale2Mem(0b100*sizeof(CRedSeaBoot),DVD_BLK_SIZE<<4,U32_MAX+'\\x01')";
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,
                              addressed("0B1<<('Z'-'A'+1)").c_str()),"Failed RAM expressions");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.cache.min==2048 && b.cache.max==32768 && b.cache.limit==0x100000000 &&
        b.devices[0].ram_addr==0x4000000,"Scale2Mem or RAM address differs");
  c.dsk_cache_size_exp="2+3 | 4*3>>1";
  const auto fixed=addressed("0x100000000+64*1024*1024");
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,fixed.c_str()),
        "Could not configure a fixed RAM drive");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.devices[0].ram_addr==0x104000000 && b.devices[0].blocks.max==0x40000 &&
        b.devices[1].prt_num==INT64_MIN,"Fixed RAM drive lost its address or size");
  reject(image,addressed("-1"));
  reject(image,addressed("1<<63"));
  reject(image,addressed("0;Foo()"));
  reject(legacy,fixed);
  auto cfg2=image;
  Store<uint32_t>(cfg2,cfg,0x32474643);
  reject(cfg2,standard);
  Store<uint16_t>(cfg2,cfg+12,sizeof(CKCfgBoot4));
  reject(cfg2,fixed);
  c.boot_drv_let='B';
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,ram),
        "Could not select an allocated RAM drive for BootRAM");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.boot_drv_let=='B' && b.devices[0].type==BDT_RAM &&
        !b.devices[0].ram_addr && !b.devices[1].let,"RAM boot record differs");
  c.boot_drv_let='A';
  reject(image,ram);
  std::string boot_ram=ram;
  boot_ram[boot_ram.find("'B'")+1]='A';
  boot_ram.replace(boot_ram.find("RAM_dsk=0")+8,1,"0x4000000");
  reject(cfg2,boot_ram);
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,boot_ram.c_str()),
        "Could not select a fixed RAM drive for BootRAM");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.boot_drv_let=='A' && b.devices[0].let=='A' && b.devices[0].ram_addr==0x4000000 &&
        !b.devices[1].let,"Fixed RAM boot record differs");
  c.boot_drv_let='T';
  Check(NativeKernelConfigure(cfg2.data(),cfg2.size(),c,standard.c_str()) &&
        Record<CKCfgBoot4>(cfg2,boot).devices[0].prt_num==INT64_MIN,
        "CFG2 lost its RAM partition sentinel");
  auto mount_image=[](const std::string &name) {
    return "bd=BlkDevNextFreeSlot('M',3);bd->unit=0;\nbd->file_dsk_name=AStrNew(\""+name+
           "\");\nbd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n"
           "BlkDevAdd(bd,-9223372036854775808,0,0);\n";
  };
  const auto iso=mount_image("T:/Probe.ISO.C");
  reject(legacy,iso);
  for (const char *name:{"","T:/","relative","T:/bad\npath","T:/a\"b","T:/a\\b"})
    reject(image,mount_image(name));
  const auto longest=mount_image("T:/"+std::string(STR_LEN-4,'x'));
  auto cfg4=image;
  Store<uint16_t>(cfg4,cfg+12,sizeof(CKCfgBoot4));
  reject(cfg4,standard);
  Store<uint32_t>(cfg4,cfg,0x34474643);
  reject(cfg4,longest+longest+iso);
  const auto eight=many.substr(0,8*std::strlen(hd)),nine=eight+hd;
  Check(NativeKernelConfigure(cfg4.data(),cfg4.size(),c,eight.c_str()) &&
        NativeKernelConfigure(configured.data(),configured.size(),c,nine.c_str()),
        "Unexpected device capacity for CFG4 or CFG5");
  reject(cfg4,nine);
  Check(NativeKernelConfigure(cfg4.data(),cfg4.size(),c,(longest+longest).c_str()),
        "CFG4 lost the last byte of its name pool");
  const auto earlier=Record<CKCfgBoot4>(cfg4,boot);
  Check(earlier.devices[1].name_offset==STR_LEN && !earlier.names.paths[287] &&
        std::strlen(earlier.names.paths+STR_LEN)==STR_LEN-1 &&
        std::equal(image.begin()+boot+sizeof(earlier),image.begin()+init,cfg4.begin()+boot+sizeof(earlier)),
        "CFG4 changed the bytes after its boot record");
  reject(image,mount_image("T:/"+std::string(STR_LEN-3,'x')));
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,(longest+iso).c_str()),
        "Could not configure ISO reads");
  b=Record<CKCfgBoot>(configured,boot);
  Check(b.devices[0].name_offset==0 && b.devices[1].name_offset==STR_LEN &&
        !std::strcmp(b.names.paths+STR_LEN,"T:/Probe.ISO.C"),"ISO names differ");
  Check(NativeKernelConfigure(legacy.data(),legacy.size(),c,standard.c_str()),
        "Could not repack CFG1");
  auto old=Record<CKCfgBoot1>(legacy,boot);
  Check(old.cache.min==9 && old.cache.max==9 && old.devices[1].let=='T' &&
        old.devices[0].blocks.limit==0x80000000,"CFG1 settings differ");
  constexpr const char *writer=
      "bd=BlkDevNextFreeSlot('Q',4);bd->unit=0;\n"
      "bd->max_blk=(Scale2Mem(4096,65536)/2+BLK_SIZE)-1;\n"
      "bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n"
      "BlkDevAdd(bd,-9223372036854775808,0,0);\n";
  c.dsk_cache_size_exp="BIOSTotalMem>>16";
  const auto mixed=longest+writer+iso+standard;
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,mixed.c_str()),
        "Could not mix image names and boot calculations");
  b=Record<CKCfgBoot>(configured,boot);
  const auto &write_size=b.devices[1].blocks;
  const auto first=b.devices[0].name_offset,second=b.devices[2].name_offset;
  int64_t count;
  Check(first==b.cache.max+1 && write_size.min==KCFG_EXPR_SIZE &&
        write_size.limit==first+STR_LEN && second==write_size.limit+write_size.max+1 &&
        std::strlen(b.names.paths+first)==STR_LEN-1 &&
        !std::strcmp(b.names.paths+second,"T:/Probe.ISO.C") &&
        KCfgReadSize(write_size,b.names,
                     [](auto a,auto z,auto limit) { return KCfgScale2Mem(1<<29,a,z,limit); },
                     [] { return 1<<30; },count) && count==10240,
        "A boot calculation overwrote an image name or changed its block count");
  reject(cfg4,longest+writer+longest+standard);
  Check(NativeKernelConfigure(cfg4.data(),cfg4.size(),c,mixed.c_str()),
        "CFG4 lost boot calculations");
  const auto prior=Record<CKCfgBoot4>(cfg4,boot);
  Check(prior.devices[2].name_offset==second && prior.cache.max==b.cache.max &&
        !std::memcmp(prior.names.paths,b.names.paths,sizeof(prior.names.paths)),
        "CFG4 and CFG5 disagree on mixed names and calculations");

  // Mount2 emits one statement group per drive in the user's order.
  std::string all;
  for (char letter='A';letter<='Z';letter++) {
    std::string group;
    if (letter<='B') group=ram;
    else if (letter<='L') group=hd;
    else if (letter<='P') group=mount_image("T:/"+std::string(STR_LEN-4,letter));
    else if (letter<='S') group=writer;
    else {
      group=dvd;
      if (letter!='T') group[group.rfind(",1);")+1]='0';
    }
    group[group.find('\'')+1]=letter;
    all+=group;
  }
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,all.c_str()),
        "Cannot configure all 26 drives");
  b=Record<CKCfgBoot>(configured,boot);
  for (unsigned i=0;i<KCFG_DEVICE_SLOTS;i++) {
    const auto &dev=b.devices[i];
    Check(dev.let=='A'+i,"Lost drive order");
    if (dev.let>='M' && dev.let<='P') {
      auto name="T:/"+std::string(STR_LEN-4,dev.let);
      Check(dev.name_offset<=sizeof(b.names.paths)-STR_LEN &&
            !std::memcmp(b.names.paths+dev.name_offset,name.c_str(),STR_LEN),
            "Truncated or aliased an ISO path");
    } else if (dev.let>='Q' && dev.let<='S')
      Check(dev.blocks.limit>4*STR_LEN &&
            KCfgReadSize(dev.blocks,b.names,
                         [](auto a,auto z,auto limit) {return KCfgScale2Mem(1<<29,a,z,limit);},
                         [] {return 1<<30;},count) && count==10240,
            "Lost late block counts after four ISO names");
  }
  reject(image,all+ram);
  std::string over;
  while (over.size()<longest.size()*(KCFG_NAME_BYTES/STR_LEN+1)) over+=longest;
  reject(image,over);
  reject(legacy,standard);
  c.dsk_cache_size_exp="0";
  Check(NativeKernelConfigure(configured.data(),configured.size(),c,standard.c_str()),
        "Could not replace boot calculations with fixed sizes");
  b=Record<CKCfgBoot>(configured,boot);
  Check(std::ranges::all_of(b.names.paths,[](char ch) {return !ch;}),
        "Stale expressions survived reconfiguration");
  const auto deep=std::string(64,'(')+"1"+std::string(64,')');
  c.dsk_cache_size_exp=deep.c_str();
  reject(image,ram);
  std::string nested="1";
  for (int i=0;i<32;i++) nested="AbsI64("+nested+")";
  c.dsk_cache_size_exp=nested.c_str();
  reject(image,ram);
  std::cout<<"Verified CFG1 through CFG5, 26 boot devices, four image paths and boot calculations\n";
}

static void VerifyDistro(const Bytes &image)
{
  constexpr size_t limit=BOOT_RAM_FILE_LIMIT-BOOT_RAM_BASE;
  constexpr const char *dvd="bd=BlkDevNextFreeSlot('T',5);bd->unit=0;GetBaseUnit(bd);"
                            "BlkDevAdd(bd,-9223372036854775808,0,1);";
  const auto patch=ReadLE(image,offsetof(CBinFile,patch_table_offset),8);
  const auto cfg=BIN_HEADER_SIZE+3+ReadLE(image,BIN_HEADER_SIZE+1,2)-16;
  const auto base=BOOT_RAM_BASE+patch;
  Check(image.size()+32<=limit && ReadLE(image,cfg,4)==0x35474643,"No CFG5 debug space");
  CKCfg c{};
  c.boot_drv_let='T';
  c.home_dir="::/Home";
  c.dsk_cache_size_exp="0";
  c.opts[CFG_DBG_DISTRO]=1;
  Bytes body(limit-image.size(),0xA5);
  auto pack=[&](const Bytes &input,size_t addr,size_t bytes,int64_t expected) {
    size_t size=input.size();
    auto *p=KernelImageAlloc(size,nullptr);
    std::memcpy(p,input.data(),size);
    auto *before=p;
    c.dbg_distro_start=reinterpret_cast<const char *>(addr);
    auto status=NativeKernelDistro(p,size,c,dvd,body.data(),bytes,nullptr);
    Check(status==expected,"Unexpected debug distribution status "+std::to_string(status));
    if (status!=NL_OK)
      Check(before==p && size==input.size() && !std::memcmp(p,input.data(),size),
            "Failed debug embedding changed the kernel");
    Bytes result(p,p+size);
    KernelImageFree(p);
    return result;
  };
  const auto packed=pack(image,base+16,9,NL_OK);
  Check(packed.size()==image.size()+32 && ReadLE(packed,24,8)==packed.size() &&
        ReadLE(packed,16,8)==patch+25 &&
        std::all_of(packed.begin()+patch,packed.begin()+patch+16,[](auto b){return !b;}) &&
        std::equal(body.begin(),body.begin()+9,packed.begin()+patch+16) &&
        std::equal(image.begin()+patch,image.end(),packed.begin()+patch+25),
        "Debug gap, BINFILE, header or exports differ");
  Check(pack(image,base,body.size(),NL_OK).size()==limit,"Exact fit failed");
  pack(image,base,body.size()+1,NL_OVERFLOW);
  pack(image,UINT64_MAX,2,NL_OVERFLOW);
  pack(image,base-1,1,NL_CONFIG);
  pack(image,base,0,NL_CONFIG);
  pack(packed,base+25,1,NL_CONFIG);
  const size_t first=SYS_16MEG_AREA_LIMIT;
  const size_t last=BOOT_RAM_BASE+BOOT_DVD_HIGH_LIMIT-(image.size()-patch)-1;
  const auto high=pack(image,first,body.size(),NL_OK);
  const auto h=Record<CKernel>(high,0);
  const auto end=BOOT_DVD_HIGH_OFFSET+body.size();
  Check(BootDVDHighHeader(h.h,high.size()) && h.boot_patch_table_base==BOOT_DVD_HIGH_MARK &&
        h.h.patch_table_offset==end && high.size()>=end+image.size()-patch &&
        std::all_of(high.begin()+patch,high.begin()+BOOT_DVD_HIGH_OFFSET,[](auto b){return !b;}) &&
        std::equal(body.begin(),body.end(),high.begin()+BOOT_DVD_HIGH_OFFSET) &&
        std::equal(image.begin()+patch,image.end(),high.begin()+end),
        "Wrong high debug header, gap, drive or exports");
  pack(image,first-1,1,NL_OVERFLOW);
  Check(pack(image,last,1,NL_OK).size()==BOOT_DVD_HIGH_LIMIT,
        "Last high debug byte did not fit");
  pack(image,last+1,1,NL_OVERFLOW);
  auto legacy=image;
  legacy[cfg-4]=0;
  pack(legacy,first,1,NL_CONFIG);
  legacy[cfg+3]='4';
  Store<uint16_t>(legacy,cfg+12,sizeof(CKCfgBoot4));
  pack(legacy,base,1,NL_OK);
  legacy[cfg+3]='3';
  pack(legacy,base,1,NL_CONFIG);
  c.opts[CFG_DBG_DISTRO]=0;
  Check(NativeKernelConfigure(legacy.data(),legacy.size(),c,dvd),"CFG3 repack failed");
  Check(KCfgDistroRange(base+16,9,base,base+25,BOOT_RAM_FILE_LIMIT) &&
        !KCfgDistroRange(base-1,1,base,base+25,BOOT_RAM_FILE_LIMIT) &&
        !KCfgDistroRange(base+16,10,base,base+25,BOOT_RAM_FILE_LIMIT) &&
        !KCfgDistroRange(base,UINT64_MAX,base,base+25,BOOT_RAM_FILE_LIMIT),
        "Unsafe embedded RAM range");
  std::cout<<"Verified debug kernel boundaries and preserved export bytes\n";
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
    VerifyConfig(expected);
    VerifyDistro(expected);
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
