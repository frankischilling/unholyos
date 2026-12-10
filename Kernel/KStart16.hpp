#pragma once

#include "KernelA.hpp"

struct CKernel
{
  CBinFile h;
  uint32_t jmp,boot_src,boot_blk,boot_patch_table_base,sys_run_level;
  uint64_t compile_time [[gnu::packed]];
  uint32_t boot_base;
  uint16_t mem_E801[2];
  CMemE820 mem_E820[48];
  uint64_t mem_physical_space [[gnu::packed]];
  CSysLimitBase sys_gdt_ptr;
  uint16_t sys_pci_busses;
  uint8_t gdt_align[8];
  CGDT sys_gdt;
};

// Native boot data follows the reference CKernel layout.
struct CRAMBoot
{
  uint32_t signature,entry,font_address,e820_count;
  uint64_t dvd_compile_time;
  uint32_t dvd_src,dvd_blk;
};

constexpr uintptr_t BOOT_RAM_BASE=0x7C00, BOOT_RAM_FILE_LIMIT=0x96600;
constexpr uintptr_t BOOT_RAM_LIMIT=0x97000, BOOT_STK_SIZE=BLK_SIZE;
constexpr uintptr_t BOOT_DVD_RELOC_SIZE=BLK_SIZE,
                    BOOT_DVD_RELOC_BASE=BOOT_RAM_LIMIT-BOOT_STK_SIZE-BOOT_DVD_RELOC_SIZE;
static_assert(BOOT_RAM_FILE_LIMIT<=BOOT_DVD_RELOC_BASE &&
              (BOOT_DVD_RELOC_BASE-BOOT_RAM_BASE)%DVD_BLK_SIZE==0);
constexpr uint32_t RAM_BOOT_SIGNATURE=0x314D4152; // RAM1

static_assert(offsetof(CKernel,boot_src)==36 &&
              offsetof(CKernel,boot_patch_table_base)==44 &&
              offsetof(CKernel,compile_time)==52 &&
              offsetof(CKernel,boot_base)==60 &&
              offsetof(CKernel,mem_physical_space)==1028 &&
              offsetof(CKernel,sys_gdt)==1056 &&
              sizeof(CKernel)==5280);
static_assert(offsetof(CRAMBoot,entry)==4 &&
              offsetof(CRAMBoot,dvd_src)==24 &&
              offsetof(CRAMBoot,dvd_compile_time)==16 &&
              sizeof(CRAMBoot)==32);

extern "C" CRAMBoot SYS_RAM_BOOT;
