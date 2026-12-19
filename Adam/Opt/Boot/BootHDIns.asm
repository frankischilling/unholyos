%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

SECTION .text
GLOBAL BootHDInsRecordHC
EXTERN BootHDInsRecordCpp

HOLYC_CPP BootHDInsRecordHC,BootHDInsRecordCpp,1

SECTION .rodata
GLOBAL BHD_START,BHD_TEMPLATE_END

BHD_START:
	INCBIN BHD_FILE
BHD_TEMPLATE_END:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
