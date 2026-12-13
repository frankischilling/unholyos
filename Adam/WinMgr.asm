%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

%ifdef WINMGR_KERNEL
GLOBAL RefreshHC,WinQueIPMsgsHC,WinCalcIdlesHC
EXTERN RefreshCpp,WinQueIPMsgsCpp,WinCalcIdles
HOLYC_CPP RefreshHC,RefreshCpp,2
HOLYC_CPP WinQueIPMsgsHC,WinQueIPMsgsCpp,1
HOLYC_CPP WinCalcIdlesHC,WinCalcIdles,0

GLOBAL WinMgrTaskEntry
EXTERN WinMgrTaskInitCpp,WinMgrLoopCpp,WinMgrCatchCpp,SysTryHC,SysUntryCpp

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
	CALL	WinMgrCatchCpp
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
