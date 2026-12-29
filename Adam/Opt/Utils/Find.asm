%include "Kernel/KernelA.inc"

GLOBAL PopUpFindMenuHC,FindFileHC
EXTERN PopUpFindMenuCpp,FindFileCpp
GLOBAL FindHC,FileOccHC
EXTERN FindCpp,FileOccCpp

SECTION .text
BITS 64
HOLYC_CPP PopUpFindMenuHC,PopUpFindMenuCpp,0
HOLYC_CPP FindFileHC,FindFileCpp,4
HOLYC_COMMAND FindHC,FindCpp,4
HOLYC_CPP FileOccHC,FileOccCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
