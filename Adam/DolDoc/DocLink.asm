%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocFileEdHC,EdLinkCvtHC,DocLinkChkHC,DocLinkFileHC
EXTERN DocFileEdCpp,EdLinkCvtCpp,DocLinkChkCpp,DocLinkFileGuestCpp
GLOBAL EdLinkCvtHomeHC
EXTERN EdLinkCvtPaths
GLOBAL DocFileEdHomeHC
EXTERN DocFileEdHomeCpp

SECTION .text
BITS 64

HOLYC_COMMAND DocFileEdHC,DocFileEdCpp,5
; The Home overlay passes the writable filename in slot six.
HOLYC_COMMAND DocFileEdHomeHC,DocFileEdHomeCpp,6,0,0,DocFileEdHC
HOLYC_COMMAND EdLinkCvtHC,EdLinkCvtCpp,5,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND EdLinkCvtHomeHC,EdLinkCvtPaths,6,0,HC_CALL_PRINT_HEAP,EdLinkCvtHC

HOLYC_COMMAND DocLinkChkHC,DocLinkChkCpp,2,1,HC_CALL_USER
HOLYC_COMMAND DocLinkFileHC,DocLinkFileGuestCpp,2,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
