%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL NativeKernelImageMain,NativeKernelImageHC,NativeKernelImageFileHC
EXTERN NativeKernelImageCpp,NativeKernelImageFileCpp

NativeKernelImageMain:
	RET

HOLYC_CPP NativeKernelImageHC,NativeKernelImageCpp,5
HOLYC_CPP NativeKernelImageFileHC,NativeKernelImageFileCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
