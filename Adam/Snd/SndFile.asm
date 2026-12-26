%include "Kernel/KernelA.inc"

GLOBAL SndFileCreateHC
EXTERN SndFileCreateCpp

SECTION .text
BITS 64

HOLYC_CPP SndFileCreateHC,SndFileCreateCpp,7

SECTION .note.GNU-stack noalloc noexec nowrite progbits
