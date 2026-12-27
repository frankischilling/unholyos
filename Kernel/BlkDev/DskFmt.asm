%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DrvTypeSetHC
EXTERN DrvTypeSetCpp,RaiseHolyC

SECTION .text
BITS 64
DrvTypeSetHC:
	HC_FRAME_SETUP 2
	CALL	DrvTypeSetCpp
	TEST	RAX,RAX
	JNS	HC_RETURN_U8_2
	; Keep the throwing PC inside DrvTypeSet, followed by its caller.
	MOV	EDI,'Drv'
	CALL	RaiseHolyC
	UD2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
