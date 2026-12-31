%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SPutCharHC,OutStrHC,MPrintQHC,MPrintqHC
EXTERN SPutCharCpp,OutStrCpp,MPrintQCpp,MPrintqCpp

SECTION .text
BITS 64
HOLYC_COMMAND SPutCharHC,SPutCharCpp,3,0,HC_CALL_USER
HOLYC_COMMAND OutStrHC,OutStrCpp,5,0,HC_CALL_USER
HOLYC_COMMAND MPrintQHC,MPrintQCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MPrintqHC,MPrintqCpp,2,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
