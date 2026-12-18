%include "Kernel/KernelA.inc"

GLOBAL DocBorderNewHC,PopUpTermRightHC,TermRightClickLinkHC
EXTERN DocBorderNewCpp,PopUpTermRightCpp,TermRightClickLinkCpp

SECTION .text
BITS 64

HOLYC_CPP DocBorderNewHC,DocBorderNewCpp,1
HOLYC_CPP PopUpTermRightHC,PopUpTermRightCpp,1
HOLYC_CPP TermRightClickLinkHC,TermRightClickLinkCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
