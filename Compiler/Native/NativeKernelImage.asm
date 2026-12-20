%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL NativeKernelImageMain,NativeKernelImageHC,NativeKernelImageFileHC
EXTERN NativeKernelImageCpp,NativeKernelImageFileCpp
GLOBAL NativeKernelConfigFileHC
EXTERN NativeKernelConfigFileCpp

NativeKernelImageMain:
	RET

HOLYC_CPP NativeKernelImageHC,NativeKernelImageCpp,5
HOLYC_CPP NativeKernelImageFileHC,NativeKernelImageFileCpp,3
HOLYC_CPP NativeKernelConfigFileHC,NativeKernelConfigFileCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
