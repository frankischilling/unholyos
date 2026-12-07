%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

%ifdef WINMGR_KERNEL
GLOBAL WinMgrTaskEntry
EXTERN WinMgrTaskInitCpp,WinMgrLoopCpp,SysTryHC,SysUntryCpp,BeepCpp

WinMgrTaskEntry:
	PUSH	RBP
	MOV	RBP,RSP
	AND	RSP,-16
	CALL	WinMgrTaskInitCpp
.try:
	; Kernel handlers are linked below 1 MiB.
	PUSH	.untry
	PUSH	.catch
	CALL	SysTryHC
	CALL	WinMgrLoopCpp
.catch:
	; TestExcept enters the handler with RSP aligned for a C++ call.
	MOV	EDI,62
	XOR	ESI,ESI
	CALL	BeepCpp
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.untry:
	CLD
	CALL	SysUntryCpp
	JMP	.try
%else
GLOBAL WinCursorPosSetHC
EXTERN WinCursorPosSetCpp
HOLYC_CPP WinCursorPosSetHC,WinCursorPosSetCpp,4
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
