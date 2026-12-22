%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocFileEdHC,EdLinkCvtHC,DocLinkChkTypeHC,DocLinkChkHC,DocLinkFileHC
EXTERN DocFileEdCpp,EdLinkCvtCpp,DocLinkChkTypeCpp,DocLinkChkCpp,DocLinkFileCpp
GLOBAL DocFileReadHC
EXTERN DocFileReadCpp

SECTION .text
BITS 64

; Both calls take five stack arguments and return a full register.
DocFileEdHC:
	LEA	RAX,[REL DocFileEdCpp]
	JMP	DocLinkCall
EdLinkCvtHC:
	LEA	RAX,[REL EdLinkCvtCpp]
DocLinkCall:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,[RBP+48]
	HC_FRAME_CALL RAX,5
	RET	40

HOLYC_CPP DocLinkChkTypeHC,DocLinkChkTypeCpp,1,1
HOLYC_CPP DocLinkChkHC,DocLinkChkCpp,2,1
HOLYC_CPP DocLinkFileHC,DocLinkFileCpp,2
; The private read adapter passes the editable Home path in slot four.
HOLYC_CPP DocFileReadHC,DocFileReadCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
