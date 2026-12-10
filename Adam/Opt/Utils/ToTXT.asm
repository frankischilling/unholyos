%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL Doc2TXTHC,ToTXTHC
EXTERN Doc2TXTCpp,ToTXTCpp

HOLYC_CPP Doc2TXTHC,Doc2TXTCpp,1
HOLYC_CPP ToTXTHC,ToTXTCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
