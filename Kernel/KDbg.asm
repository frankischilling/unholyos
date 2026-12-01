%include "Kernel/KernelA.inc"

GLOBAL ChkCodePtrHC,ChkOnStkHC,UnusedStkHC,CallerHC,TaskCallerHC,StkRepHC,CallerRepHC
EXTERN ChkCodePtrCpp,ChkOnStkCpp,UnusedStkCpp,CallerCpp,TaskCallerCpp,StkRepCpp,CallerRepCpp
GLOBAL SysGetStr2HC
EXTERN SysGetStr2Cpp

SECTION .text
BITS 64

HOLYC_CPP ChkCodePtrHC,ChkCodePtrCpp,1
HOLYC_CPP ChkOnStkHC,ChkOnStkCpp,2
HOLYC_CPP SysGetStr2HC,SysGetStr2Cpp,1

UnusedStkHC:
	; Measure the guest stack before C++ alignment and spills.
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,RSP
	HC_FRAME_CALL UnusedStkCpp
	RET	8

CallerHC:
	HC_FRAME_ENTER
	MOV	RDI,RBP
	MOV	RSI,[RBP+16]
	HC_FRAME_CALL CallerCpp
	RET	8

TaskCallerHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,RBP
	HC_FRAME_CALL TaskCallerCpp
	RET	24

StkRepHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,RBP
	HC_FRAME_CALL StkRepCpp
	RET	8

CallerRepHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,RBP
	HC_FRAME_CALL CallerRepCpp
	RET	16

SECTION .note.GNU-stack noalloc noexec nowrite progbits
