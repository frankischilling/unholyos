%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SysGlblsInitHC,SysGrInitHC,TimersInitHC,KMainHC
EXTERN SysGlblsInit,SysGrInit,TimersInit,KMainCpp

SECTION .text
BITS 64
HOLYC_CPP SysGlblsInitHC,SysGlblsInit,0
HOLYC_CPP SysGrInitHC,SysGrInit,0
HOLYC_CPP TimersInitHC,TimersInit,0
HOLYC_CPP KMainHC,KMainCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
