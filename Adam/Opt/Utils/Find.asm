%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL FindHC,FileOccHC
EXTERN FindCpp,FileOccCpp

SECTION .text
BITS 64
HOLYC_CPP FindHC,FindCpp,4
HOLYC_CPP FileOccHC,FileOccCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
