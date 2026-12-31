%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL Doc2PlainTextHC,PrsDollarCmdHC,PrsDollarCmdReadHC
EXTERN Doc2PlainTextFrameCpp,PrsDollarCmdCpp,PrsDollarCmdReadCpp
EXTERN SysTryHC,SysUntryHC

HOLYC_COMMAND Doc2PlainTextHC,Doc2PlainTextFrameCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND PrsDollarCmdHC,PrsDollarCmdCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND PrsDollarCmdReadHC,PrsDollarCmdReadCpp,3,0,0,PrsDollarCmdHC

SECTION .note.GNU-stack noalloc noexec nowrite progbits
