%include "Kernel/KernelA.inc"

GLOBAL DocBinDelHC
EXTERN DocBinDel

SECTION .text
BITS 64
HOLYC_CPP DocBinDelHC,DocBinDel,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
