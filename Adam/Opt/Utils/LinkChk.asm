%include "Kernel/KernelA.inc"

GLOBAL LinkChkDocHC,LinkChkFileHC
EXTERN LinkChkDocCpp,LinkChkFileCpp
GLOBAL LinkChkHC
EXTERN LinkChkCpp,_FREE,_MALLOC

SECTION .text
BITS 64

HOLYC_COMMAND LinkChkDocHC,LinkChkDocCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND LinkChkFileHC,LinkChkFileCpp,2,0,HC_CALL_USER
HOLYC_COMMAND LinkChkHC,LinkChkCpp,2,0,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
