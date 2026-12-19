%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DiffHC,ZipRepHC
EXTERN DiffCpp,ZipRepCpp

SECTION .text
BITS 64
HOLYC_CPP DiffHC,DiffCpp,3
HOLYC_CPP ZipRepHC,ZipRepCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
