%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL RedSeaCdHC
EXTERN RedSeaCdCpp

SECTION .text
BITS 64
HOLYC_CPP RedSeaCdHC,RedSeaCdCpp,2,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
