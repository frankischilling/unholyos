%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL GetBaseUnitHC
EXTERN GetBaseUnitCpp

SECTION .text
BITS 64
HOLYC_CPP GetBaseUnitHC,GetBaseUnitCpp,1,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
