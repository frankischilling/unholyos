%include "Kernel/KernelA.inc"

GLOBAL DocBorderNewHC,TermRightClickLinkHC
EXTERN DocBorderNewCpp,TermRightClickLinkCpp

SECTION .text
BITS 64

HOLYC_CPP DocBorderNewHC,DocBorderNewCpp,1
HOLYC_CPP TermRightClickLinkHC,TermRightClickLinkCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
