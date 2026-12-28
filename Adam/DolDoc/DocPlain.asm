%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL Doc2PlainTextHC,PrsDollarCmdHC
EXTERN Doc2PlainTextCpp,PrsDollarCmdCpp

HOLYC_CPP Doc2PlainTextHC,Doc2PlainTextCpp,2
HOLYC_COMMAND PrsDollarCmdHC,PrsDollarCmdCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
