%include "Kernel/KernelA.inc"

GLOBAL DocLinkFileHC
EXTERN DocLinkFileCpp

SECTION .text
BITS 64

HOLYC_CPP DocLinkFileHC,DocLinkFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
