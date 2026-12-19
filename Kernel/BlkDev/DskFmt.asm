%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DrvTypeSetHC
EXTERN DrvTypeSetCpp

SECTION .text
BITS 64
HOLYC_CPP DrvTypeSetHC,DrvTypeSetCpp,2,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
