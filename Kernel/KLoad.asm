%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL LoadOneImportHC,LoadPass1HC,LoadPass2HC,LoadHC,LoadKernelHC
EXTERN LoadOneImportCpp,LoadPass1Cpp,LoadPass2Cpp,LoadCpp,LoadKernelCpp

HOLYC_COMMAND LoadOneImportHC,LoadOneImportCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND LoadPass1HC,LoadPass1Cpp,3,0,HC_CALL_USER
HOLYC_COMMAND LoadPass2HC,LoadPass2Cpp,3,0,HC_CALL_USER
HOLYC_COMMAND LoadHC,LoadCpp,3,0,HC_CALL_USER
HOLYC_COMMAND LoadKernelHC,LoadKernelCpp,0,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
