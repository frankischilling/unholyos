%include "Kernel/KernelA.inc"

GLOBAL ACDictGenHC
EXTERN ACDictGenCpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN
HOLYC_CPP ACDictGenHC,ACDictGenCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
