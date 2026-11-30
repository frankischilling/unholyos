%include "Kernel/KernelA.inc"

GLOBAL AdamFileHC
EXTERN AdamFileCpp

SECTION .text
BITS 64

HOLYC_CPP AdamFileHC,AdamFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
