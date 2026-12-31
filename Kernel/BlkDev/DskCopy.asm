%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL CopySingleZHC
EXTERN CopySingleZCpp

SECTION .text
BITS 64
HOLYC_COMMAND CopySingleZHC,CopySingleZCpp,2,1,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
