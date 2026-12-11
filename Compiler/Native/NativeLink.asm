%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL NativeLinkMain:function,NativeLinkHC:function,NativeLinkFileHC:function
GLOBAL NativeLinkObjectsHC:function,NativeLinkFilesHC:function
GLOBAL NativeKernelLinkHC:function,NativeKernelLinkFilesHC:function
EXTERN NativeLinkCpp,NativeLinkFileCpp,NativeLinkObjectsCpp,NativeLinkFilesCpp
EXTERN NativeKernelLinkCpp,NativeKernelLinkFilesCpp

NativeLinkMain:
	RET

HOLYC_CPP NativeLinkHC,NativeLinkCpp,7
HOLYC_CPP NativeLinkFileHC,NativeLinkFileCpp,4
HOLYC_CPP NativeLinkObjectsHC,NativeLinkObjectsCpp,7
HOLYC_CPP NativeLinkFilesHC,NativeLinkFilesCpp,5
HOLYC_CPP NativeKernelLinkHC,NativeKernelLinkCpp,6
HOLYC_CPP NativeKernelLinkFilesHC,NativeKernelLinkFilesCpp,5

SECTION .note.GNU-stack noalloc noexec nowrite progbits
