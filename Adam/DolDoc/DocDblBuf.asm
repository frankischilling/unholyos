%include "Kernel/KernelA.inc"

GLOBAL DocPutHC
EXTERN DocPutCpp

SECTION .text
BITS 64
HOLYC_CPP DocPutHC,DocPutCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
