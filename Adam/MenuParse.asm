%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL MenuParseBodyHC
EXTERN MenuParseBodyCpp
HOLYC_CPP MenuParseBodyHC,MenuParseBodyCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
