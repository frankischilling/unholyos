%include "Kernel/KernelA.inc"

GLOBAL ACHashAddHC,ACSingleFileAddHC,ACMainFileLstTraverseHC
EXTERN ACHashAddCpp,ACSingleFileAddCpp,ACMainFileLstTraverseCpp

SECTION .text
BITS 64
HOLYC_CPP ACHashAddHC,ACHashAddCpp,1
HOLYC_CPP ACSingleFileAddHC,ACSingleFileAddCpp,1
HOLYC_CPP ACMainFileLstTraverseHC,ACMainFileLstTraverseCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
