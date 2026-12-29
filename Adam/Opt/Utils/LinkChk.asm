%include "Kernel/KernelA.inc"

GLOBAL LinkChkDocHC,LinkChkFileHC
EXTERN LinkChkDocCpp,LinkChkFileCpp
GLOBAL LinkChkHC
EXTERN LinkChkCpp

SECTION .text
BITS 64

HOLYC_CPP LinkChkDocHC,LinkChkDocCpp,2
HOLYC_CPP LinkChkFileHC,LinkChkFileCpp,2
HOLYC_COMMAND LinkChkHC,LinkChkCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
