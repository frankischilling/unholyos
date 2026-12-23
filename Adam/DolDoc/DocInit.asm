%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocInitHC
EXTERN DocInit

SECTION .text
BITS 64

HOLYC_CPP DocInitHC,DocInit,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
