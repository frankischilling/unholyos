%include "Kernel/KernelA.inc"

GLOBAL DskPrtHC
EXTERN DskPrtCpp

SECTION .text
BITS 64
HOLYC_PRINT DskPrtHC,DskPrtCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
