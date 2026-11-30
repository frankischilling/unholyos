%include "Kernel/KernelA.inc"

GLOBAL DocLinkChkTypeHC,DocLinkChkHC,DocLinkFileHC
EXTERN DocLinkChkTypeCpp,DocLinkChkCpp,DocLinkFileCpp

SECTION .text
BITS 64

HOLYC_CPP DocLinkChkTypeHC,DocLinkChkTypeCpp,1,1
HOLYC_CPP DocLinkChkHC,DocLinkChkCpp,2,1
HOLYC_CPP DocLinkFileHC,DocLinkFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
