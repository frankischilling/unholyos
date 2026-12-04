%include "Kernel/KernelA.inc"

GLOBAL DrawCtrlsHC
EXTERN DrawCtrlsCpp

SECTION .text
BITS 64
HOLYC_CPP DrawCtrlsHC,DrawCtrlsCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
