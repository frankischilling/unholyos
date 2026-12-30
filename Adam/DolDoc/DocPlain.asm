%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL Doc2PlainTextHC,PrsDollarCmdHC,PrsDollarCmdReadHC
EXTERN Doc2PlainTextCpp,PrsDollarCmdCpp,PrsDollarCmdReadCpp

HOLYC_CPP Doc2PlainTextHC,Doc2PlainTextCpp,2
HOLYC_COMMAND PrsDollarCmdHC,PrsDollarCmdCpp,2
HOLYC_COMMAND PrsDollarCmdReadHC,PrsDollarCmdReadCpp,3,0,0,PrsDollarCmdHC

SECTION .note.GNU-stack noalloc noexec nowrite progbits
