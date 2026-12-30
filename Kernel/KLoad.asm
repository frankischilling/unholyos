%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL LoadOneImportHC,LoadPass1HC,LoadPass2HC,LoadHC,LoadKernelHC
EXTERN LoadOneImportCpp,LoadPass1Cpp,LoadPass2Cpp,LoadCpp,LoadKernelCpp

HOLYC_CPP LoadOneImportHC,LoadOneImportCpp,3
HOLYC_CPP LoadPass1HC,LoadPass1Cpp,3
HOLYC_CPP LoadPass2HC,LoadPass2Cpp,3
HOLYC_CPP LoadHC,LoadCpp,3
HOLYC_CPP LoadKernelHC,LoadKernelCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
