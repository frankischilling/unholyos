%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL NativeLinkMain:function,NativeLinkHC:function,NativeLinkFileHC:function
EXTERN NativeLinkCpp,NativeLinkFileCpp

NativeLinkMain:
	RET

HOLYC_CPP NativeLinkHC,NativeLinkCpp,7
HOLYC_CPP NativeLinkFileHC,NativeLinkFileCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
