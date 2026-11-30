%include "Kernel/KernelA.inc"

GLOBAL DocBorderNewHC
EXTERN DocBorderNewCpp

SECTION .text
BITS 64

HOLYC_CPP DocBorderNewHC,DocBorderNewCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
