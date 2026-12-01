%include "Kernel/KernelA.inc"

GLOBAL AdamFileHC,PopUpFileHC
EXTERN AdamFileCpp,PopUpFileCpp

SECTION .text
BITS 64

HOLYC_CPP AdamFileHC,AdamFileCpp,2
HOLYC_CPP PopUpFileHC,PopUpFileCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
