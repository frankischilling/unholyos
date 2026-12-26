%include "Kernel/KernelA.inc"

GLOBAL ACDictGenHC
EXTERN ACDictGenCpp

SECTION .text
BITS 64
HOLYC_CPP ACDictGenHC,ACDictGenCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
