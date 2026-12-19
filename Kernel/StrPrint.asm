%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SPutCharHC,OutStrHC,MPrintQHC,MPrintqHC
EXTERN SPutCharCpp,OutStrCpp,MPrintQCpp,MPrintqCpp

SECTION .text
BITS 64
HOLYC_CPP SPutCharHC,SPutCharCpp,3
HOLYC_CPP OutStrHC,OutStrCpp,5
HOLYC_CPP MPrintQHC,MPrintQCpp,2
HOLYC_CPP MPrintqHC,MPrintqCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
