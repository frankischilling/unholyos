%include "Kernel/KernelA.inc"

BITS 64
SECTION .text

GLOBAL HeapLogMAllocGuestHC
EXTERN HeapLogMAllocCpp
HeapLogMAllocGuestHC:
	; Preserve the callback frame linked by Kernel/Mem/MAllocFree.asm.
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,RBP
	HC_FRAME_CALL HeapLogMAllocCpp
	RET	8

GLOBAL HeapLogFreeGuestHC
EXTERN HeapLogFreeCpp
HOLYC_CPP HeapLogFreeGuestHC,HeapLogFreeCpp,1

GLOBAL HeapLogGuestHC
EXTERN HeapLogCpp
HOLYC_CPP HeapLogGuestHC,HeapLogCpp,2,1

GLOBAL HeapLogAddrRepGuestHC
EXTERN HeapLogAddrRepCpp
HOLYC_CPP HeapLogAddrRepGuestHC,HeapLogAddrRepCpp,1

GLOBAL HeapLogSizeRepGuestHC
EXTERN HeapLogSizeRepCpp
HOLYC_CPP HeapLogSizeRepGuestHC,HeapLogSizeRepCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
