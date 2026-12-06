#include "../../../Kernel/KernelB.hpp"
#include "../../../Kernel/KLoadRecords.hpp"
#include "../../../Kernel/KStart16.hpp"

extern "C" {
extern const uint8_t SYS_RAM_REBOOT[],SYS_RAM_REBOOT_END[];
int64_t HiCallCpp(const void *machine_code);
uint8_t *HiMemCpyCpp(void *dst,const void *src,size_t cnt);
void MPHaltHC();
void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                 const uintptr_t *frame);
}

struct CBootRAMCode
{
  const uint8_t *start;
  size_t size,entry_offset;
  uint32_t entry;
};

static CBootRAMCode BootRAMOriginal(const uint8_t *image,const CBinFile &header)
{
  const auto *base=image+BIN_HEADER_SIZE;
  // KStart16.HC::SYS_KERNEL starts with a 16-bit near jump.
  if (*base!=0xE9)
    return {};

  struct CRecord
  {
    const uint8_t *raw,*offsets;
    const char *name;
    uint64_t bytes;
    uint32_t value;
    uint8_t type;
  };
  uint32_t kernel=UINT32_MAX,source=UINT32_MAX,mem_base=UINT32_MAX;
  uint32_t start=UINT32_MAX,end=UINT32_MAX,entry=UINT32_MAX;
  const struct {
    const char *name;
    uint32_t &value;
  } exports[] {
      {"SYS_KERNEL",kernel}, {"SYS_BOOT_SRC",source}, {"MEM_BOOT_BASE",mem_base},
      {"SYS_RAM_REBOOT",start}, {"SYS_RAM_REBOOT_END",end}, {"CORE0_32BIT_INIT",entry},
  };

  const uint8_t *patches=nullptr;
  uint32_t patch_count=0;
  if (!LoadPatchRecords<CRecord>(image,header,[&](const CRecord &rec) {
        if (rec.raw==image+header.patch_table_offset && rec.type==IET_ABS_ADDR) {
          patches=rec.offsets;
          patch_count=rec.value;
        }
        if (rec.type==IET_REL32_EXPORT)
          for (const auto &symbol : exports)
            if (!StrCmpCpp(reinterpret_cast<const uint8_t *>(symbol.name),
                           reinterpret_cast<const uint8_t *>(rec.name))) {
              if (symbol.value!=UINT32_MAX)
                return false;
              symbol.value=rec.value;
              break;
            }
        return true;
      }))
    return {};
  constexpr size_t first_code=sizeof(CKernel)-BIN_HEADER_SIZE;
  const size_t payload=header.patch_table_offset-BIN_HEADER_SIZE;
  if (!patches || kernel || source!=offsetof(CKernel,boot_src)-BIN_HEADER_SIZE ||
      mem_base!=offsetof(CKernel,boot_base)-BIN_HEADER_SIZE ||
      start<first_code || end<=start || end>payload ||
      entry<first_code || entry>=start)
    return {};

  // The target kernel's copied trampoline needs its own absolute jump
  // address. Leave the relocation table for CORE0_32BIT_INIT to apply.
  size_t fixup=0;
  for (size_t i=0;i<patch_count;i++) {
    const auto offset=ReadWidth(patches+i*4,4);
    if (offset+4<=start || offset>=end)
      continue;
    if (fixup || offset<=start || offset+4>end || ReadWidth(base+offset,4)!=entry)
      return {};
    fixup=offset-start;
  }
  if (!fixup)
    return {};
  return {base+start,end-start,fixup,uint32_t(BOOT_RAM_BASE+BIN_HEADER_SIZE+entry)};
}

static CBootRAMCode BootRAMCode(const uint8_t *image,size_t size,uint32_t boot_base)
{
  const auto &header=reinterpret_cast<const CKernel *>(image)->h;
  if (header.bin_signature!=BIN_SIGNATURE_VAL || header.file_size!=size ||
      header.patch_table_offset<sizeof(CKernel) || header.patch_table_offset>=size)
    return {};
  if (header.org==INVALID_PTR)
    return BootRAMOriginal(image,header);
  if (header.org!=boot_base || header.patch_table_offset<sizeof(CKernel)+sizeof(CRAMBoot))
    return {};

  const auto &boot=*reinterpret_cast<const CRAMBoot *>(image+sizeof(CKernel));
  if (boot.signature!=RAM_BOOT_SIGNATURE ||
      boot.entry<BOOT_RAM_BASE+sizeof(CKernel)+sizeof(CRAMBoot) ||
      boot.entry>=BOOT_RAM_BASE+header.patch_table_offset)
    return {};
  return {SYS_RAM_REBOOT,uintptr_t(SYS_RAM_REBOOT_END)-uintptr_t(SYS_RAM_REBOOT),0,0};
}

extern "C" void BootRAMCpp(const char *filename)
{//Softboot Kernel.BIN file. No hardware reset.
  constexpr uintptr_t high_start=0x100000;
  constexpr size_t start=offsetof(CKernel,boot_base);
  auto *lo_image=reinterpret_cast<uint8_t *>(uintptr_t(MEM_BOOT_BASE)-sizeof(CBinFile));
  if (!filename)
    filename="::/Kernel.BIN.C";

  size_t size;
  uint8_t *hi_image;
  do {
    if (!(hi_image=FileReadCpp(filename,&size,nullptr))) {
      const uint64_t arg=uintptr_t(filename);
      PrintErrCpp("File not found: \"%s\".\n",1,&arg,nullptr);
      return;
    }
  } while (uintptr_t(hi_image)<high_start);

  if (size<sizeof(CKernel) || size>BOOT_RAM_FILE_LIMIT-BOOT_RAM_BASE) {
    Free(hi_image);
    return;
  }
  const auto code=BootRAMCode(hi_image,size,MEM_BOOT_BASE);
  if (!code.start) {
    Free(hi_image);
    return;
  }

  uint8_t *sys_ram_reboot;
  do {
    if (!(sys_ram_reboot=MAlloc(code.size,CurrentTask()->code_heap))) {
      Free(hi_image);
      return;
    }
  } while (uintptr_t(sys_ram_reboot)<high_start);

  const auto &old=*reinterpret_cast<const CKernel *>(lo_image);
  auto &image=*reinterpret_cast<CKernel *>(hi_image);
  image.boot_src=BOOT_SRC_RAM;
  image.boot_blk=0;
  image.boot_patch_table_base=BOOT_RAM_BASE+image.h.patch_table_offset;
  image.sys_run_level=old.sys_run_level&(RLF_VGA|RLF_16BIT);
  HiMemCpyCpp(hi_image+start,lo_image+start,sizeof(CKernel)-start);
  if (image.h.org!=INVALID_PTR) {
    const auto &old_boot=*reinterpret_cast<const CRAMBoot *>(lo_image+sizeof(CKernel));
    auto &boot=*reinterpret_cast<CRAMBoot *>(hi_image+sizeof(CKernel));
    boot.font_address=old_boot.font_address;
    boot.e820_count=old_boot.e820_count;
    boot.dvd_src=old_boot.dvd_src;
    boot.dvd_blk=old_boot.dvd_blk;
    boot.dvd_compile_time=old_boot.dvd_compile_time;
  }

  asm volatile("cli" ::: "memory");
  if (__atomic_load_n(&mp_cnt,__ATOMIC_ACQUIRE)>1)
    MPHaltHC();
  HiMemCpyCpp(sys_ram_reboot,code.start,code.size);
  if (code.entry_offset)
    __builtin_memcpy(sys_ram_reboot+code.entry_offset,&code.entry,sizeof(code.entry));
  HiMemCpyCpp(lo_image,hi_image,size);
  HiCallCpp(sys_ram_reboot);
}
