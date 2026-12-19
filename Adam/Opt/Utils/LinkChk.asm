%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL LinkChkHC
EXTERN LinkChkCpp

SECTION .text
BITS 64

HOLYC_CPP LinkChkHC,LinkChkCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
