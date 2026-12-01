%include "Kernel/KernelA.inc"

GLOBAL AdamFileHC,PopUpFileHC,PopUpRunFileHC
EXTERN AdamFileCpp,PopUpFileCpp,PopUpRunFileCpp

SECTION .text
BITS 64

HOLYC_CPP AdamFileHC,AdamFileCpp,2
HOLYC_CPP PopUpFileHC,PopUpFileCpp,4
HOLYC_PRINT PopUpRunFileHC,PopUpRunFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
