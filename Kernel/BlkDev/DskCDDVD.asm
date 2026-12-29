%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL ISOInitHC
EXTERN ISOInitCpp

SECTION .text
BITS 64
HOLYC_COMMAND ISOInitHC,ISOInitCpp,2,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
