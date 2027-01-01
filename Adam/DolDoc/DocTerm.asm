%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocBorderNewHC,DocTermNewHC,PopUpTermRightHC,TermRightClickLinkHC
EXTERN DocBorderNewCpp,DocTermNewGuestCpp,PopUpTermRightCpp,TermRightClickLinkCpp

SECTION .text
BITS 64

HOLYC_COMMAND DocBorderNewHC,DocBorderNewCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocTermNewHC,DocTermNewGuestCpp,0,0,HC_CALL_USER
HOLYC_COMMAND PopUpTermRightHC,PopUpTermRightCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND TermRightClickLinkHC,TermRightClickLinkCpp,2,0,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
