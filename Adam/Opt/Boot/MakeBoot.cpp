#include "../../../Compiler/CompilerA.hpp"

bool MakeBoot()
{
  return ExePutS(
      "#define KERNEL_BIN_C \"Kernel.BIN.C\"\n"
      "#define BOOT_DIR \"/0000Boot\"\n"
      "#define BOOT_DIR_KERNEL_BIN_C BOOT_DIR \"/0000\" KERNEL_BIN_C\n"
      "#define BOOT_DIR_BOOTMHD2_BIN_C BOOT_DIR \"/BootMHD2.BIN.C\"\n"
      "#define BOOT_DIR_OLDMBR_BIN_C BOOT_DIR \"/OldMBR.BIN.C\"\n",
      nullptr,CCF_JUST_LOAD).okay;
}
