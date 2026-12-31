%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/SerialDev/Message.HC.
SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

GLOBAL InputFilterTaskHC
EXTERN InputFilterTaskCpp,SysTryHC,SysUntryHC
InputFilterTaskHC:
	HC_FRAME_SETUP 0
	MOV	RDI,RBP
	LEA	RSI,[REL .execute]
	CALL	InputFilterTaskCpp
	JMP	HC_RETURN_0
.execute:
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	; Only ExePrint has arguments after the first. Protect that job
	; and let the filter release it even if its text throws.
	TEST	RCX,RCX
	JZ	.delete
	; SysTry saves the stack address. The nested call can overwrite
	; these four words, so the catch only discards them.
	PUSH	R8
	PUSH	RCX
	PUSH	RDI
	PUSH	RDX
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	POP	RDX
	POP	RDI
	POP	RCX
	POP	R8
	HC_INVOKE_PUSH HC_CALL_PRINT_HEAP
	CALL	RDX
	MOV	RSP,RBX
	JMP	.untry
.catch:
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.accepted:
	CLD
	ADD	RSP,32
.untry:
	CALL	SysUntryHC
	JMP	HC_INVOKE_LEAVE
.delete:
	PUSH	RDI
	CALL	RDX
	JMP	HC_INVOKE_LEAVE

GLOBAL ScanMsgHC
EXTERN ScanMsgCpp
HOLYC_CPP ScanMsgHC,ScanMsgCpp,4
GLOBAL FlushMsgsHC
EXTERN FlushMsgsCpp
HOLYC_CPP FlushMsgsHC,FlushMsgsCpp,1
GLOBAL GetMsgHC
EXTERN GetMsgCpp
HOLYC_CPP GetMsgHC,GetMsgCpp,4
GLOBAL ScanCharHC
EXTERN ScanCharCpp
HOLYC_CPP ScanCharHC,ScanCharCpp,0
GLOBAL ScanKeyHC
EXTERN ScanKeyGuestCpp
HOLYC_COMMAND ScanKeyHC,ScanKeyGuestCpp,3,0,HC_CALL_USER
GLOBAL GetKeyHC
EXTERN GetKeyGuestCpp
HOLYC_COMMAND GetKeyHC,GetKeyGuestCpp,3,0,HC_CALL_USER
GLOBAL GetCharHC
EXTERN GetCharGuestCpp
HOLYC_COMMAND GetCharHC,GetCharGuestCpp,3,0,HC_CALL_PRINT_HEAP
GLOBAL GetStrHC
EXTERN GetStrGuestCpp,PrintHC
GetStrHC:
	HC_FRAME_SETUP 3
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
	CALL	GetStrGuestCpp
	JMP	HC_RETURN_3
.execute:
	; Only Print leaves its arguments here. A replacement fp_getstr2
	; can change RBX, so restore the stack through the callee's RET.
	LEA	RAX,[REL PrintHC]
	CMP	RDX,RAX
	JE	.print
	CALL	HC_INVOKE_USER
	CALL	RDX
	JMP	HC_INVOKE_LEAVE
.print:
	CALL	HC_INVOKE_PRINT
	CALL	RDX
	HC_INVOKE_POP HC_CALL_PRINT
GLOBAL GetSHC
EXTERN GetSGuestCpp
HOLYC_COMMAND GetSHC,GetSGuestCpp,3,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
