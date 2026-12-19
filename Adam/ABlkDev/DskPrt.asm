%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DskPrtHC
EXTERN DskPrtCpp

SECTION .text
BITS 64
HOLYC_PRINT DskPrtHC,DskPrtCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
