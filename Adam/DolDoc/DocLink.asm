%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocFileEdHC,EdLinkCvtHC,DocLinkChkHC,DocLinkFileHC
EXTERN DocFileEdCpp,EdLinkCvtCpp,DocLinkChkCpp,DocLinkFileCpp
GLOBAL DocFileEdHomeHC
EXTERN DocFileEdHomeCpp

SECTION .text
BITS 64

HOLYC_COMMAND DocFileEdHC,DocFileEdCpp,5
; The Home overlay passes the writable filename in slot six.
HOLYC_COMMAND DocFileEdHomeHC,DocFileEdHomeCpp,6,0,0,DocFileEdHC
EdLinkCvtHC:
	HC_FRAME_SETUP 5
	CALL	EdLinkCvtCpp
	JMP	HC_RETURN_5

HOLYC_COMMAND DocLinkChkHC,DocLinkChkCpp,2,1
HOLYC_CPP DocLinkFileHC,DocLinkFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
