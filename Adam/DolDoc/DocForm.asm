%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL DocFormFwdHC,DocFormBwdHC,DocDataFmtHC,DocDataScanHC,DocFormHC
GLOBAL DocMenuEndTaskCBHC,DocMenuHC,PopUpMenuHC,PopUpFormHC
EXTERN DocFormFwdCpp,DocFormBwdCpp,DocDataFmtGuestCpp,DocDataScanGuestCpp,DocFormGuestCpp
EXTERN DocMenuGuestCpp,WinToTopHC,ThrowHC,SysTryHC,SysUntryHC
EXTERN PopUpMenuGuestCpp,PopUpFormGuestCpp
EXTERN StrScanHC

HC_KERNEL_FRAMES EXTERN
HOLYC_CPP DocFormFwdHC,DocFormFwdCpp,2
HOLYC_CPP DocFormBwdHC,DocFormBwdCpp,2
HOLYC_COMMAND DocDataFmtHC,DocDataFmtGuestCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocDataScanHC,DocDataScanGuestCpp,2,1,HC_CALL_USER
; StrScan always receives the destination and my_fmt_data. Keep its
; return address and the original RBP in DocDataScan for heap hooks.
GLOBAL DocDataScanHC.scan
DocDataScanHC.scan:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	R8
	PUSH	RCX
	PUSH	BYTE 2
	PUSH	RDX
	PUSH	RSI
	CALL	StrScanHC
	ADD	RSP,40
	POP	RBP
	RET
HOLYC_COMMAND DocFormHC,DocFormGuestCpp,5,1,HC_CALL_PRINT_HEAP
DocMenuEndTaskCBHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	BYTE 1
	PUSH	BYTE 0
	CALL	WinToTopHC
	PUSH	BYTE 0
	PUSH	BYTE 0
	CALL	ThrowHC
	UD2
HOLYC_COMMAND DocMenuHC,DocMenuGuestCpp,2,0,HC_CALL_USER|HC_CALL_GUARD
HOLYC_COMMAND PopUpMenuHC,PopUpMenuGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND PopUpFormHC,PopUpFormGuestCpp,5,1,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
