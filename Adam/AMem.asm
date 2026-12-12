%include "Kernel/KernelA.inc"

BITS 64
GLOBAL TaskMemAllocedGuestHC,TaskMemUsedGuestHC,HeapRepGuestHC
GLOBAL IsInHeapCtrlGuestHC,HeapCtrlWalkGuestHC,IsInHeapGuestHC,HeapWalkGuestHC
EXTERN TaskMemAllocedCpp,TaskMemUsedCpp,HeapRepCpp,PutCharsHC
EXTERN IsInHeapCtrlCpp,HeapCtrlWalkCpp,IsInHeapCpp,HeapWalkCpp

SECTION .text
HOLYC_CPP TaskMemAllocedGuestHC,TaskMemAllocedCpp,2
HOLYC_CPP TaskMemUsedGuestHC,TaskMemUsedCpp,2

; HeapRep falls through after the last newline. Leave PutChars' RAX intact.
HeapRepGuestHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	HC_FRAME_CALL HeapRepCpp,1
	TEST	AL,AL
	JZ	.fail
	MOV	QWORD [RSP+8],10
	JMP	PutCharsHC
.fail:
	XOR	EAX,EAX
	RET	8

HOLYC_CPP IsInHeapCtrlGuestHC,IsInHeapCtrlCpp,3,1
HOLYC_CPP HeapCtrlWalkGuestHC,HeapCtrlWalkCpp,1,1
HOLYC_CPP IsInHeapGuestHC,IsInHeapCpp,3,1
HOLYC_CPP HeapWalkGuestHC,HeapWalkCpp,1,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
