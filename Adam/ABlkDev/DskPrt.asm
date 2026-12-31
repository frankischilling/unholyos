%include "Kernel/KernelA.inc"

GLOBAL DskPrtHC
EXTERN DskPrtCpp,_MALLOC,_FREE

SECTION .text
BITS 64
HOLYC_PRINT DskPrtHC,DskPrtCpp,1,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
