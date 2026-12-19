%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL BlkPoolAddHC,BlkPoolInitHC,BlkPoolsInitHC
EXTERN BlkPoolAddCpp,BlkPoolInitCpp,BlkPoolsInit

SECTION .text
BITS 64
HOLYC_CPP BlkPoolAddHC,BlkPoolAddCpp,3
HOLYC_CPP BlkPoolInitHC,BlkPoolInitCpp,2
HOLYC_CPP BlkPoolsInitHC,BlkPoolsInit,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
