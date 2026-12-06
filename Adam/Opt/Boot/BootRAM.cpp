#include "../../../Kernel/KernelB.hpp"
#include "../../../Kernel/KStart16.hpp"

extern "C" {
extern const uint8_t SYS_RAM_REBOOT[],SYS_RAM_REBOOT_END[];
int64_t HiCallCpp(const void *machine_code);
uint8_t *HiMemCpyCpp(void *dst,const void *src,size_t cnt);
void MPHaltHC();
void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                 const uintptr_t *frame);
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

  if (size<sizeof(CKernel)+sizeof(CRAMBoot) ||
      size>BOOT_RAM_FILE_LIMIT-BOOT_RAM_BASE) {
    Free(hi_image);
    return;
  }
  auto &image=*reinterpret_cast<CKernel *>(hi_image);
  auto &boot=*reinterpret_cast<CRAMBoot *>(hi_image+sizeof(CKernel));
  if (image.h.bin_signature!=BIN_SIGNATURE_VAL || image.h.org!=MEM_BOOT_BASE ||
      image.h.file_size!=size || image.h.patch_table_offset>=size ||
      boot.signature!=RAM_BOOT_SIGNATURE ||
      boot.entry<BOOT_RAM_BASE+sizeof(CKernel)+sizeof(CRAMBoot) ||
      boot.entry>=BOOT_RAM_BASE+image.h.patch_table_offset) {
    Free(hi_image);
    return;
  }

  const size_t reboot_size=uintptr_t(SYS_RAM_REBOOT_END)-uintptr_t(SYS_RAM_REBOOT);
  uint8_t *sys_ram_reboot;
  do {
    if (!(sys_ram_reboot=MAlloc(reboot_size,CurrentTask()->code_heap))) {
      Free(hi_image);
      return;
    }
  } while (uintptr_t(sys_ram_reboot)<high_start);

  const auto &old=*reinterpret_cast<const CKernel *>(lo_image);
  const auto &old_boot=*reinterpret_cast<const CRAMBoot *>(lo_image+sizeof(CKernel));
  image.boot_src=BOOT_SRC_RAM;
  image.boot_blk=0;
  image.boot_patch_table_base=BOOT_RAM_BASE+image.h.patch_table_offset;
  image.sys_run_level=old.sys_run_level&(RLF_VGA|RLF_16BIT);
  HiMemCpyCpp(hi_image+start,lo_image+start,sizeof(CKernel)-start);
  boot.font_address=old_boot.font_address;
  boot.e820_count=old_boot.e820_count;
  boot.dvd_src=old_boot.dvd_src;
  boot.dvd_blk=old_boot.dvd_blk;
  boot.dvd_compile_time=old_boot.dvd_compile_time;

  asm volatile("cli" ::: "memory");
  if (__atomic_load_n(&mp_cnt,__ATOMIC_ACQUIRE)>1)
    MPHaltHC();
  HiMemCpyCpp(sys_ram_reboot,SYS_RAM_REBOOT,reboot_size);
  HiMemCpyCpp(lo_image,hi_image,size);
  HiCallCpp(sys_ram_reboot);
}
