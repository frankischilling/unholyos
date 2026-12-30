%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocPutHC
EXTERN DocPutCpp

SECTION .text
BITS 64
HOLYC_CPP DocPutHC,DocPutCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
