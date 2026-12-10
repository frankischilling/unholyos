%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL ToDolDocHC
EXTERN ToDolDocCpp

HOLYC_CPP ToDolDocHC,ToDolDocCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
