%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

GLOBAL _MALLOC,_FREE,HeapLogCall
EXTERN MAllocOrThrowCpp,FreeCpp
EXTERN CAllocOrThrowCpp,AMAllocOrThrowCpp,ACAllocOrThrowFromHolyC
EXTERN MAllocIdentFromHolyC,AMAllocIdentCpp,MAllocAlignedCpp,CAllocAlignedCpp
EXTERN StrNewCpp,AStrNewCpp

_MALLOC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,RBP
	HC_FRAME_CALL MAllocOrThrowCpp
	RET	16

_FREE:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,RBP
	HC_FRAME_CALL FreeCpp
	RET	8

; Each HolyC convenience function originally calls MAlloc or another
; convenience function. Keep those return sites visible to Caller.
%macro HEAP_ALLOC_HOLYC 3-4
GLOBAL %1
%1:
	HC_FRAME_ENTER
	LEA	RAX,[REL .resume]
	PUSH	RAX
	PUSH	RBP
%if %0=4
	MOV	RAX,RSP
	LEA	R11,[REL %4]
	PUSH	R11
	PUSH	RAX
%endif
	MOV	RDI,[RBP+16]
%if %3=1
	MOV	RSI,RSP
%else
	MOV	RSI,[RBP+24]
%if %3=2
	MOV	RDX,RSP
%else
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,RSP
%endif
%endif
	HC_FRAME_CALL %2,%3+1
.resume:
	RET	8*%3
%endmacro

HEAP_ALLOC_HOLYC AMAllocHC,AMAllocOrThrowCpp,1
HEAP_ALLOC_HOLYC CAllocHC,CAllocOrThrowCpp,2
HEAP_ALLOC_HOLYC ACAllocHC,ACAllocOrThrowFromHolyC,1,CAllocHC.resume
HEAP_ALLOC_HOLYC MAllocIdentHC,MAllocIdentFromHolyC,2
HEAP_ALLOC_HOLYC AMAllocIdentHC,AMAllocIdentCpp,1,MAllocIdentHC.resume
HEAP_ALLOC_HOLYC MAllocAlignedHC,MAllocAlignedCpp,4
HEAP_ALLOC_HOLYC CAllocAlignedHC,CAllocAlignedCpp,4
HEAP_ALLOC_HOLYC StrNewHC,StrNewCpp,2
HEAP_ALLOC_HOLYC AStrNewHC,AStrNewCpp,1,StrNewHC.resume

; Put the HolyC allocator entry in the callback's frame chain.
HeapLogCall:
	PUSH	RBP
	MOV	RBP,RDX
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	PUSH	RSI
	CALL	RDI
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
