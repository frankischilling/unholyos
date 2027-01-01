%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

%ifdef WINMGR_KERNEL
GLOBAL RefreshHC,WinQueIPMsgsHC,WinCalcIdlesHC
GLOBAL WinMgrSleepHC,WinKeyNavMenuHC
EXTERN RefreshCpp,WinQueIPMsgsCpp,WinCalcIdles
EXTERN WinMgrSleepCpp,WinKeyNavMenu
HC_KERNEL_FRAMES EXTERN
; Refresh uses the incoming R14 for old_full_refresh when cnt<=1.
HOLYC_CPP RefreshHC,RefreshCpp,2,0,{MOV RDX,R14}
HOLYC_COMMAND WinQueIPMsgsHC,WinQueIPMsgsCpp,1,0,HC_CALL_USER
HOLYC_CPP WinCalcIdlesHC,WinCalcIdles,0
HOLYC_COMMAND WinMgrSleepHC,WinMgrSleepCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND WinKeyNavMenuHC,WinKeyNavMenu,0,1,HC_CALL_USER
%undef HC_SHARED_RETURNS

GLOBAL WinMgrTaskEntry
EXTERN WinMgrTaskInitCpp,WinMgrLoopCpp,WinMgrCatchCpp,SysTryHC,SysUntryHC

WinMgrTaskEntry:
	PUSH	RBP
	MOV	RBP,RSP
	AND	RSP,-16
	CALL	WinMgrTaskInitCpp
	TEST	AL,AL
	JNZ	.try
	; Return to the exit address supplied by Spawn if setup failed.
	LEAVE
	RET	8
.try:
	; Kernel handlers are linked below 1 MiB.
	PUSH	.untry
	PUSH	.catch
	CALL	SysTryHC
	MOV	RDI,RBP
	LEA	RSI,[REL .execute]
	CALL	WinMgrLoopCpp
.catch:
	; TestExcept enters the handler with RSP aligned for a C++ call.
	CALL	WinMgrCatchCpp
	RET
.untry:
	CLD
	CALL	SysUntryHC
	JMP	.try
	HC_COMMAND_EXECUTE HC_CALL_USER
%else
GLOBAL WinCursorPosSetHC
EXTERN WinCursorPosSetCpp
HOLYC_CPP WinCursorPosSetHC,WinCursorPosSetCpp,4
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
